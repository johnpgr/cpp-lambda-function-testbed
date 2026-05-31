#pragma once

#include "core.h"

struct String8 {
    u8* str;
    usize size;

    static constexpr inline String8 create(u8* str, usize size) noexcept {
        String8 result = {};
        result.str     = str;
        result.size    = size;
        return result;
    }

    static constexpr inline String8 create(const char* cstr) noexcept {
        String8 result = {};
        result.str     = (u8*)cstr;
        result.size    = cstr ? core::strlen(cstr) : 0;
        return result;
    }

    static constexpr inline String8 zero() noexcept {
        String8 result = {};
        return result;
    }

    constexpr inline b8 match(String8 other) const noexcept {
        if (size != other.size) {
            return false;
        }
        for (usize i = 0; i < size; ++i) {
            if (str[i] != other.str[i]) {
                return false;
            }
        }
        return true;
    }

    constexpr inline String8 substr(usize start, usize length) const noexcept {
        if (start >= size) {
            return zero();
        }
        usize available     = size - start;
        usize actual_length = (length < available) ? length : available;

        String8 result = {};
        result.str     = str + start;
        result.size    = actual_length;
        return result;
    }
};

#define str8_lit(S) String8{(u8*)(S), sizeof(S) - 1}
#define str8_varg(S) (int)((S).size), (const char*)((S).str)
