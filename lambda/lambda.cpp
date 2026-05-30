#include "lambda.h"

global i64 lambda_socket_fd = -1;
global String8 lambda_host = {};
global u16 lambda_port = 0;

static inline void parse_runtime_api(MemoryArena* arena, const char* api_env, String8* out_host, u16* out_port) noexcept {
    *out_port = 80; // default HTTP port
    if (!api_env) return;
    
    String8 s = str8_cstring(api_env);
    isize colon_idx = -1;
    for (usize i = 0; i < s.size; ++i) {
        if (s.str[i] == ':') {
            colon_idx = (isize)i;
            break;
        }
    }
    
    if (colon_idx >= 0) {
        // host is part before colon
        usize host_len = (usize)colon_idx;
        u8* host_buf = (u8*)arena_push(arena, host_len + 1, 1, true);
        core::memcpy(host_buf, s.str, host_len);
        host_buf[host_len] = '\0';
        out_host->str = host_buf;
        out_host->size = host_len;
        
        // port is part after colon
        u32 port = 0;
        for (usize i = (usize)(colon_idx + 1); i < s.size; ++i) {
            if (s.str[i] >= '0' && s.str[i] <= '9') {
                port = port * 10 + (s.str[i] - '0');
            }
        }
        if (port > 0) {
            *out_port = (u16)port;
        }
    } else {
        *out_host = s;
    }
}

static inline b8 ensure_connected() noexcept {
    if (lambda_socket_fd >= 0) {
        return true;
    }
    lambda_socket_fd = api.net.tcp_connect((const char*)lambda_host.str, lambda_port);
    return (lambda_socket_fd >= 0);
}

b8 lambda_init(MemoryArena* arena, const char* runtime_api_env) noexcept {
    if (!runtime_api_env) {
        core::printf("[Error] Missing AWS_LAMBDA_RUNTIME_API environment variable.\n");
        return false;
    }

    parse_runtime_api(arena, runtime_api_env, &lambda_host, &lambda_port);
    core::printf("[Info] Connecting to Lambda Runtime API at %s:%d\n", (const char*)lambda_host.str, (i32)lambda_port);

    return ensure_connected();
}

static inline usize parse_content_length(String8 headers) noexcept {
    for (usize i = 0; i + 15 < headers.size; ++i) {
        b8 match = true;
        const char* target = "content-length:";
        for (usize j = 0; j < 15; ++j) {
            u8 c1 = headers.str[i + j];
            u8 c2 = target[j];
            if (c1 >= 'A' && c1 <= 'Z') c1 = c1 - 'A' + 'a';
            if (c1 != c2) {
                match = false;
                break;
            }
        }
        
        if (match) {
            usize val = 0;
            usize idx = i + 15;
            while (idx < headers.size && (headers.str[idx] == ' ' || headers.str[idx] == '\t')) {
                idx++;
            }
            while (idx < headers.size && headers.str[idx] >= '0' && headers.str[idx] <= '9') {
                val = val * 10 + (headers.str[idx] - '0');
                idx++;
            }
            return val;
        }
    }
    return 0;
}

static inline String8 parse_request_id(MemoryArena* arena, String8 headers) noexcept {
    const char* target = "lambda-runtime-aws-request-id:";
    usize target_len = 30;
    
    for (usize i = 0; i + target_len < headers.size; ++i) {
        b8 match = true;
        for (usize j = 0; j < target_len; ++j) {
            u8 c1 = headers.str[i + j];
            u8 c2 = target[j];
            if (c1 >= 'A' && c1 <= 'Z') c1 = c1 - 'A' + 'a';
            if (c1 != c2) {
                match = false;
                break;
            }
        }
        
        if (match) {
            usize start = i + target_len;
            while (start < headers.size && (headers.str[start] == ' ' || headers.str[start] == '\t')) {
                start++;
            }
            usize end = start;
            while (end < headers.size && headers.str[end] != '\r' && headers.str[end] != '\n') {
                end++;
            }
            
            usize len = end - start;
            u8* dst = (u8*)arena_push(arena, len + 1, 1, true);
            core::memcpy(dst, headers.str + start, len);
            dst[len] = '\0';
            return str8(dst, len);
        }
    }
    return str8_zero();
}

b8 lambda_next_event(MemoryArena* arena, LambdaEvent* out_event) noexcept {
    if (!out_event) return false;
    if (!ensure_connected()) return false;

    char req[256];
    i32 req_len = core::snprintf(req, sizeof(req),
        "GET /2018-06-01/runtime/invocation/next HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Connection: keep-alive\r\n"
        "User-Agent: C++FreestandingRuntime\r\n\r\n",
        (const char*)lambda_host.str, (i32)lambda_port
    );

    i64 sent = api.net.send(lambda_socket_fd, req, (usize)req_len);
    if (sent <= 0) {
        // Socket broke, close and reconnect once
        api.net.close(lambda_socket_fd);
        lambda_socket_fd = -1;
        if (!ensure_connected()) return false;
        sent = api.net.send(lambda_socket_fd, req, (usize)req_len);
        if (sent <= 0) return false;
    }

    // Allocate buffer on memory arena to read response
    usize max_buf_size = 65536; // 64KB
    u8* buf = (u8*)arena_push(arena, max_buf_size, 1, false);
    if (!buf) return false;

    usize total_read = 0;
    usize body_start = 0;
    usize content_length = 0;
    b8 headers_parsed = false;

    while (true) {
        i64 bytes_recvd = api.net.recv(lambda_socket_fd, buf + total_read, max_buf_size - total_read);
        if (bytes_recvd <= 0) {
            core::printf("[Error] Socket connection dropped while reading next invocation.\n");
            api.net.close(lambda_socket_fd);
            lambda_socket_fd = -1;
            return false;
        }
        total_read += (usize)bytes_recvd;

        if (!headers_parsed) {
            String8 data = str8(buf, total_read);
            isize header_end = -1;
            for (usize i = 0; i + 3 < data.size; ++i) {
                if (data.str[i] == '\r' && data.str[i+1] == '\n' && data.str[i+2] == '\r' && data.str[i+3] == '\n') {
                    header_end = (isize)i;
                    break;
                }
            }

            if (header_end >= 0) {
                headers_parsed = true;
                body_start = (usize)(header_end + 4);

                String8 headers = str8_substr(data, 0, (usize)header_end);
                content_length = parse_content_length(headers);
                out_event->request_id = parse_request_id(arena, headers);
            }
        }

        if (headers_parsed) {
            usize body_bytes_read = total_read - body_start;
            if (body_bytes_read >= content_length) {
                // Successfully parsed body zero-copy
                out_event->body = str8(buf + body_start, content_length);
                break;
            }
        }

        if (total_read >= max_buf_size) {
            core::printf("[Error] Lambda invocation response exceeded buffer limit.\n");
            return false;
        }
    }

    return (out_event->request_id.size > 0);
}

b8 lambda_send_response(MemoryArena* arena, String8 request_id, LambdaResponse response) noexcept {
    (void)arena;
    if (request_id.size == 0) return false;
    if (!ensure_connected()) return false;

    char headers[512];
    i32 header_len = core::snprintf(headers, sizeof(headers),
        "POST /2018-06-01/runtime/invocation/%s/response HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Connection: keep-alive\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %d\r\n"
        "User-Agent: C++FreestandingRuntime\r\n\r\n",
        (const char*)request_id.str,
        (const char*)lambda_host.str, (i32)lambda_port,
        (i32)response.body.size
    );

    // Send headers
    i64 sent = api.net.send(lambda_socket_fd, headers, (usize)header_len);
    if (sent <= 0) return false;

    // Send body
    if (response.body.size > 0) {
        sent = api.net.send(lambda_socket_fd, response.body.str, response.body.size);
        if (sent <= 0) return false;
    }

    // Read and discard/consume HTTP response of the POST request to clean socket for the next GET
    u8 response_buf[2048];
    usize total_resp_read = 0;
    b8 post_resp_parsed = false;
    usize post_content_length = 0;
    usize post_body_start = 0;

    while (true) {
        i64 bytes_recvd = api.net.recv(lambda_socket_fd, response_buf + total_resp_read, sizeof(response_buf) - total_resp_read);
        if (bytes_recvd <= 0) {
            api.net.close(lambda_socket_fd);
            lambda_socket_fd = -1;
            break;
        }
        total_resp_read += (usize)bytes_recvd;

        if (!post_resp_parsed) {
            String8 resp_data = str8(response_buf, total_resp_read);
            isize header_end = -1;
            for (usize i = 0; i + 3 < resp_data.size; ++i) {
                if (resp_data.str[i] == '\r' && resp_data.str[i+1] == '\n' && resp_data.str[i+2] == '\r' && resp_data.str[i+3] == '\n') {
                    header_end = (isize)i;
                    break;
                }
            }

            if (header_end >= 0) {
                post_resp_parsed = true;
                post_body_start = (usize)(header_end + 4);
                String8 resp_headers = str8_substr(resp_data, 0, (usize)header_end);
                post_content_length = parse_content_length(resp_headers);
            }
        }

        if (post_resp_parsed) {
            usize body_bytes_read = total_resp_read - post_body_start;
            if (body_bytes_read >= post_content_length) {
                break;
            }
        }
        
        if (total_resp_read >= sizeof(response_buf)) {
            break;
        }
    }

    return true;
}
