#pragma once

#include "core.h"

struct MemoryArena {
    u8* base;
    usize size;
    usize used;

    static MemoryArena create(usize size) noexcept;
    void release() noexcept;

    inline void* push(
        usize push_size,
        usize align = 8,
        b32 zero    = true
    ) noexcept {
        if (!base || push_size == 0) {
            return nullptr;
        }

        // Align the current used position
        usize alignment_mask = align - 1;
        usize aligned_used   = (used + alignment_mask) & ~alignment_mask;

        if (aligned_used + push_size > size) {
            return nullptr;
        }

        void* result = base + aligned_used;
        used         = aligned_used + push_size;

        if (zero) {
            core::memset(result, 0, push_size);
        }

        return result;
    }

    template <typename T> inline T* push(usize count = 1) noexcept {
        return (T*)push(count * sizeof(T), alignof(T), true);
    }

    inline void pop(usize pos) noexcept {
        if (pos < size) {
            used = pos;
        } else {
            used = size;
        }
    }

    inline void clear() noexcept {
        pop(0);
    }
};
