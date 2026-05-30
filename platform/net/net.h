#ifndef NET_H
#define NET_H

#include "core.h"

namespace net {
    i64 tcp_connect(const char* host, u16 port) noexcept;
    void close(i64 socket_fd) noexcept;
    i64 send(i64 socket_fd, const void* data, usize size) noexcept;
    i64 recv(i64 socket_fd, void* buf, usize size) noexcept;
} // namespace net

#endif // NET_H
