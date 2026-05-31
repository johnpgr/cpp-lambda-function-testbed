#include "arena.h"
#include "../../platform/syscalls.h"

MemoryArena MemoryArena::create(usize size) noexcept {
    MemoryArena arena = {};
    if (size == 0) {
        return arena;
    }

    void* base = sys::mmap(
        nullptr,
        size,
        LINUX_PROT_READ | LINUX_PROT_WRITE,
        LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS,
        -1,
        0
    );

    if (base != LINUX_MAP_FAILED) {
        arena.base = (u8*)base;
        arena.size = size;
        arena.used = 0;
    }
    return arena;
}

void MemoryArena::release() noexcept {
    if (base && size > 0) {
        sys::munmap(base, size);
        base = nullptr;
        size = 0;
        used = 0;
    }
}
