#include "net.h"
#include "../syscalls.h"

// Helper to convert host short to network short (big-endian)
static inline u16 host_to_net_short(u16 host_short) noexcept {
    return ((host_short & 0xFF) << 8) | ((host_short >> 8) & 0xFF);
}

// Helper to convert dotted decimal string IP to 32-bit network byte order
// integer
static inline u32 parse_ipv4_net(const char* ip_str) noexcept {
    if (!ip_str)
        return 0;
    u32 bytes[4]  = {0, 0, 0, 0};
    i32 idx       = 0;
    const char* p = ip_str;
    while (*p && idx < 4) {
        if (*p == '.') {
            idx++;
        } else if (*p >= '0' && *p <= '9') {
            bytes[idx] = bytes[idx] * 10 + (*p - '0');
        }
        p++;
    }
    return (bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];
}

struct linux_sockaddr_in {
    u16 sin_family;
    u16 sin_port;
    u32 sin_addr;
    u8 sin_zero[8];
};

namespace net {

i64 tcp_connect(const char* host, u16 port) noexcept {
    if (!host)
        return -1;

    i64 sockfd = sys::socket(LINUX_AF_INET, LINUX_SOCK_STREAM, 0);
    if (sockfd < 0) {
        core::printf("[Error] Failed to create TCP socket: %d\n", (i32)sockfd);
        return -1;
    }

    linux_sockaddr_in addr = {};
    addr.sin_family        = LINUX_AF_INET;
    addr.sin_port          = host_to_net_short(port);
    addr.sin_addr          = parse_ipv4_net(host);

    i64 res = sys::connect(sockfd, &addr, sizeof(addr));
    if (res < 0) {
        core::printf(
            "[Error] Failed to connect to %s:%d (error: %d)\n",
            host,
            (i32)port,
            (i32)res
        );
        sys::close(sockfd);
        return -1;
    }

    return sockfd;
}

void close(i64 socket_fd) noexcept {
    if (socket_fd >= 0) {
        sys::close(socket_fd);
    }
}

i64 send(i64 socket_fd, const void* data, usize size) noexcept {
    if (socket_fd < 0 || !data || size == 0)
        return 0;

    u8* src         = (u8*)data;
    usize remaining = size;
    while (remaining > 0) {
        i64 written = sys::write(socket_fd, src, remaining);
        if (written <= 0) {
            core::printf(
                "[Error] Socket write failed (error: %d)\n",
                (i32)written
            );
            break;
        }
        src       += (usize)written;
        remaining -= (usize)written;
    }
    return (i64)(size - remaining);
}

i64 recv(i64 socket_fd, void* buf, usize size) noexcept {
    if (socket_fd < 0 || !buf || size == 0)
        return 0;
    return sys::read(socket_fd, buf, size);
}

} // namespace net
