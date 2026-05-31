#pragma once

#include "buf.h"

struct HttpHeaders {
    Buf buf;

    static constexpr inline HttpHeaders create(
        char* buffer,
        usize capacity
    ) noexcept {
        HttpHeaders result = {};
        result.buf         = Buf::create(buffer, capacity);
        return result;
    }

    static inline HttpHeaders create(
        MemoryArena* a,
        usize initial_capacity = 256
    ) noexcept {
        HttpHeaders result = {};
        result.buf         = Buf::create(a, initial_capacity);
        return result;
    }

    constexpr inline HttpHeaders& add(
        const char* key,
        const char* value
    ) noexcept {
        if (!key || !value)
            return *this;
        buf.put(key).put(": ").put(value).put("\r\n");
        return *this;
    }

    constexpr inline HttpHeaders& add_int(const char* key, i32 value) noexcept {
        if (!key)
            return *this;
        buf.put(key).put(": ").put_i32(value).put("\r\n");
        return *this;
    }

    constexpr inline HttpHeaders& finalize() noexcept {
        buf.put("\r\n");
        return *this;
    }

    inline const char* c_str() const noexcept {
        return buf.c_str();
    }

    inline usize size() const noexcept {
        return buf.size();
    }

    inline b8 is_ok() const noexcept {
        return buf.is_ok();
    }

    inline String8 as_str8() const noexcept {
        return buf.as_str8();
    }
};
