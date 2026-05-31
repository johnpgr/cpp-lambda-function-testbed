#pragma once

#include "core.h"
#include "memory/arena.h"
#include "containers/string8.h"

struct Buf {
    char* data;
    usize cap;
    usize len;
    MemoryArena* arena;
    b8 ok;

    static constexpr inline Buf create(char* buffer, usize capacity) noexcept {
        Buf result  = {};
        result.data = buffer;
        result.cap  = capacity;
        result.ok   = (buffer && capacity > 0);
        if (result.data && result.cap > 0) {
            result.data[0] = '\0';
        }
        return result;
    }

    static inline Buf create(
        MemoryArena* a,
        usize initial_capacity = 256
    ) noexcept {
        Buf result   = {};
        result.arena = a;
        result.cap   = initial_capacity;
        result.ok    = true;
        if (a && initial_capacity > 0) {
            if (!__builtin_is_constant_evaluated()) {
                result.data = (char*)a->push(initial_capacity, 1, false);
            }
            if (!result.data) {
                result.cap = 0;
                result.ok  = false;
            } else {
                result.data[0] = '\0';
            }
        }
        return result;
    }

    constexpr inline void grow(usize needed) noexcept {
        if (!arena) {
            ok = false;
            return;
        }

        usize required_cap = len + needed + 1; // +1 for null terminator
        if (required_cap <= cap) {
            return;
        }

        usize new_cap = cap * 2;
        if (new_cap < required_cap) {
            new_cap = required_cap;
        }

        // Check if we can grow in-place at the top of the arena
        if (data && (u8*)data + cap == arena->base + arena->used) {
            usize extra = new_cap - cap;
            if (arena->used + extra <= arena->size) {
                arena->used += extra;
                cap          = new_cap;
                return;
            }
        }

        // Allocate a new block
        char* new_data = nullptr;
        if (!__builtin_is_constant_evaluated()) {
            new_data = (char*)arena->push(new_cap, 1, false);
        }
        if (!new_data) {
            ok = false;
            return;
        }

        if (data && len > 0) {
            core::memcpy(new_data, data, len);
        }
        data = new_data;
        cap  = new_cap;
    }

    constexpr inline Buf& put(char c) noexcept {
        if (!data) {
            grow(1);
            if (!ok)
                return *this;
        }

        if (len + 2 > cap) { // Need 1 char + 1 null terminator
            grow(1);
            if (!ok)
                return *this;
        }

        if (len + 1 < cap) {
            data[len++] = c;
            data[len]   = '\0';
        } else {
            ok = false;
        }
        return *this;
    }

    constexpr inline Buf& put(const char* s) noexcept {
        if (!s)
            return *this;
        return put(s, core::strlen(s));
    }

    constexpr inline Buf& put(const char* s, usize count) noexcept {
        if (!s || count == 0)
            return *this;

        if (!data || len + count + 1 > cap) {
            grow(count);
            if (!ok) {
                // Write whatever fits
                usize remaining = cap > len ? cap - len - 1 : 0;
                if (remaining > 0) {
                    core::memcpy(data + len, s, remaining);
                    len       += remaining;
                    data[len]  = '\0';
                }
                return *this;
            }
        }

        core::memcpy(data + len, s, count);
        len       += count;
        data[len]  = '\0';
        return *this;
    }

    constexpr inline Buf& put_i32(i32 val) noexcept {
        if (val == 0) {
            put('0');
            return *this;
        }
        char digits[16];
        i32 i  = 0;
        b8 neg = false;
        i64 v  = val;
        if (v < 0) {
            neg = true;
            v   = -v;
        }
        do {
            digits[i++]  = '0' + (v % 10);
            v           /= 10;
        } while (v > 0 && i < 16);

        if (neg) {
            put('-');
        }
        char tmp_buf[16];
        i32 j = 0;
        while (i > 0) {
            tmp_buf[j++] = digits[--i];
        }
        tmp_buf[j] = '\0';
        put(tmp_buf, (usize)j);
        return *this;
    }

    constexpr inline Buf& put_u64(u64 val) noexcept {
        char digits[24];
        i32 i = 0;
        u64 v = val;
        do {
            digits[i++]  = '0' + (v % 10);
            v           /= 10;
        } while (v > 0 && i < 24);

        char tmp_buf[24];
        i32 j = 0;
        while (i > 0) {
            tmp_buf[j++] = digits[--i];
        }
        tmp_buf[j] = '\0';
        put(tmp_buf, (usize)j);
        return *this;
    }

    constexpr inline Buf& put_escaped(const char* s) noexcept {
        if (!s)
            return *this;
        return put_escaped(s, core::strlen(s));
    }

    constexpr inline Buf& put_escaped(const char* s, usize count) noexcept {
        if (!s || count == 0)
            return *this;
        for (usize i = 0; i < count; ++i) {
            char c = s[i];
            if (c == '"' || c == '\\') {
                put('\\');
            }
            put(c);
        }
        return *this;
    }

    // Getter utilities
    inline const char* c_str() const noexcept {
        return data ? data : "";
    }

    inline usize size() const noexcept {
        return len;
    }

    inline usize capacity() const noexcept {
        return cap;
    }

    inline b8 is_ok() const noexcept {
        return ok;
    }

    inline String8 as_str8() const noexcept {
        return String8::create((u8*)data, len);
    }
};
