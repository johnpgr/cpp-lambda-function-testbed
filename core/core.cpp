#include "core.h"
#include "../platform/syscalls.h"

namespace core {

NORETURN void exit(i32 status) noexcept {
    sys::exit(status);
    while (1) {
    } // Guarantee termination
}

void print_raw(const char* message, usize len) noexcept {
    if (!message || len == 0)
        return;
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
