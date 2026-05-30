#include "platform.h"

extern "C" {
    char** environ = nullptr;
}

#if defined(__aarch64__)
__asm__(".global _start\n"
        "_start:\n"
        "ldr x0, [sp]\n"           // argc
        "add x1, sp, #8\n"         // argv = sp + 8
        "add x2, x0, #1\n"         // argc + 1
        "add x2, x1, x2, lsl #3\n" // envp = argv + (argc + 1) * 8
        "adrp x3, environ\n"
        "str x2, [x3, #:lo12:environ]\n"
        "bl nomain_entry\n");
#else
#error "This freestanding backend exclusively targets ARM64 / AArch64 architectures."
#endif

#include "linux.h"

// ============================================================================
// Global functions implementation
// ============================================================================
namespace core {

NORETURN void exit(i32 status) noexcept {
    sys::exit(status);
    while (1) {} // Guarantee termination
}

void print_raw(const char* message, usize len) noexcept {
    if (!message || len == 0) return;
    sys::write(2, message, len);
}

void printv(const char* format, va_list args) noexcept {
    char buf[16384];
    va_list args_copy;
    va_copy(args_copy, args);
    i32 len = core::vsnprintf(buf, sizeof(buf), format, args_copy);
    va_end(args_copy);
    if (len > 0) {
        core::print_raw(buf, (usize)len);
    }
}

void printf_ptr(const char* format, ...) noexcept {
    va_list args;
    va_start(args, format);
    core::printv(format, args);
    va_end(args);
}

} // namespace core

// Physically separate implementations included in Unity Build order
#include "../core/memory/arena_linux.cpp"
#include "files/files.cpp"
#include "net/net_linux.cpp"

void platform_init(PlatformApi* api) noexcept {
    if (api) {
        api->quit = false;

        api->fs.read_entire_file  = linux_read_entire_file;
        api->fs.write_entire_file = linux_write_entire_file;

        api->net.tcp_connect = linux_tcp_connect;
        api->net.close       = linux_close;
        api->net.send        = linux_send;
        api->net.recv        = linux_recv;
    }
}
