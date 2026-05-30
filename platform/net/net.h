#ifndef PLATFORM_NET_H
#define PLATFORM_NET_H

#include "core.h"

typedef struct NetApi {
    i64 (*tcp_connect)(const char* host, u16 port) noexcept;
    void (*close)(i64 socket_fd) noexcept;
    i64 (*send)(i64 socket_fd, const void* data, usize size) noexcept;
    i64 (*recv)(i64 socket_fd, void* buf, usize size) noexcept;
} NetApi;

#endif // PLATFORM_NET_H
