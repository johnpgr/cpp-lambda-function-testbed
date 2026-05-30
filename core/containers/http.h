#ifndef CORE_HTTP_H
#define CORE_HTTP_H

#include "core.h"

// ============================================================================
// HTTP Header Builder Macros
// ============================================================================
// Usage:
//   char hdrs[512];
//   HTTP_HEADER_BEGIN(hdrs);
//   HTTP_HEADER_APPEND(hdrs, "Content-Type", "application/json");
//   HTTP_HEADER_APPEND(hdrs, "Connection",   "keep-alive");
//   HTTP_HEADER_FINALIZE(hdrs);
//   // hdrs now contains "Content-Type: application/json\r\nConnection: keep-alive\r\n\r\n"
//   // HTTP_HEADER_LEN(hdrs) gives the total written length (excluding null terminator)
//
// For dynamic values, use HTTP_HEADER_APPEND_FMT which accepts a printf-style
// format string and arguments for the value portion:
//   HTTP_HEADER_APPEND_FMT(hdrs, "Content-Length", "%d", (i32)body_size);

#define HTTP_HEADER_BEGIN(buf) \
    usize _http_hdr_##buf##_pos = 0

#define HTTP_HEADER_APPEND(buf, key, value) \
    do { \
        usize _hk_len = core::strlen(key); \
        usize _hv_len = core::strlen(value); \
        usize _needed = _hk_len + 2 + _hv_len + 2; /* "key: value\r\n" */ \
        if (_http_hdr_##buf##_pos + _needed + 1 <= sizeof(buf)) { \
            core::memcpy((buf) + _http_hdr_##buf##_pos, (key), _hk_len); \
            _http_hdr_##buf##_pos += _hk_len; \
            (buf)[_http_hdr_##buf##_pos++] = ':'; \
            (buf)[_http_hdr_##buf##_pos++] = ' '; \
            core::memcpy((buf) + _http_hdr_##buf##_pos, (value), _hv_len); \
            _http_hdr_##buf##_pos += _hv_len; \
            (buf)[_http_hdr_##buf##_pos++] = '\r'; \
            (buf)[_http_hdr_##buf##_pos++] = '\n'; \
            (buf)[_http_hdr_##buf##_pos] = '\0'; \
        } \
    } while(0)

#define HTTP_HEADER_APPEND_FMT(buf, key, fmt, ...) \
    do { \
        usize _hk_len = core::strlen(key); \
        if (_http_hdr_##buf##_pos + _hk_len + 2 + 1 <= sizeof(buf)) { \
            core::memcpy((buf) + _http_hdr_##buf##_pos, (key), _hk_len); \
            _http_hdr_##buf##_pos += _hk_len; \
            (buf)[_http_hdr_##buf##_pos++] = ':'; \
            (buf)[_http_hdr_##buf##_pos++] = ' '; \
            usize _hdr_rem = sizeof(buf) - _http_hdr_##buf##_pos; \
            i32 _hdr_written = core::snprintf((buf) + _http_hdr_##buf##_pos, _hdr_rem, fmt, __VA_ARGS__); \
            if (_hdr_written > 0) _http_hdr_##buf##_pos += (usize)_hdr_written; \
            if (_http_hdr_##buf##_pos + 3 <= sizeof(buf)) { \
                (buf)[_http_hdr_##buf##_pos++] = '\r'; \
                (buf)[_http_hdr_##buf##_pos++] = '\n'; \
                (buf)[_http_hdr_##buf##_pos] = '\0'; \
            } \
        } \
    } while(0)

#define HTTP_HEADER_FINALIZE(buf) \
    do { \
        if (_http_hdr_##buf##_pos + 3 <= sizeof(buf)) { \
            (buf)[_http_hdr_##buf##_pos++] = '\r'; \
            (buf)[_http_hdr_##buf##_pos++] = '\n'; \
            (buf)[_http_hdr_##buf##_pos] = '\0'; \
        } \
    } while(0)

#define HTTP_HEADER_LEN(buf) (_http_hdr_##buf##_pos)

#endif // CORE_HTTP_H
