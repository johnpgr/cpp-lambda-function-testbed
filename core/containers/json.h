#pragma once

#include "buf.h"

struct JsonWriter {
    Buf buf;
    b8 need_comma_stack[8];
    u8 depth;

    static constexpr inline JsonWriter create(
        char* buffer,
        usize capacity
    ) noexcept {
        JsonWriter result = {};
        result.buf        = Buf::create(buffer, capacity);
        result.buf.put('{');
        return result;
    }

    static inline JsonWriter create(
        MemoryArena* a,
        usize initial_capacity = 256
    ) noexcept {
        JsonWriter result = {};
        result.buf        = Buf::create(a, initial_capacity);
        result.buf.put('{');
        return result;
    }

    constexpr inline void comma() noexcept {
        if (depth < 8) {
            if (need_comma_stack[depth]) {
                buf.put(',');
            }
            need_comma_stack[depth] = true;
        }
    }

    constexpr inline JsonWriter& str(
        const char* key,
        const char* value
    ) noexcept {
        if (!key || !value)
            return *this;
        comma();
        buf.put('"').put(key).put("\":\"");
        buf.put_escaped(value);
        buf.put('"');
        return *this;
    }

    constexpr inline JsonWriter& num(const char* key, i32 value) noexcept {
        if (!key)
            return *this;
        comma();
        buf.put('"').put(key).put("\":");
        buf.put_i32(value);
        return *this;
    }

    constexpr inline JsonWriter& raw(
        const char* key,
        const char* value
    ) noexcept {
        if (!key || !value)
            return *this;
        comma();
        buf.put('"').put(key).put("\":").put(value);
        return *this;
    }

    constexpr inline JsonWriter& obj_begin(const char* key) noexcept {
        if (!key)
            return *this;
        comma();
        buf.put('"').put(key).put("\":{");
        if (depth + 1 < 8) {
            depth++;
            need_comma_stack[depth] = false;
        } else {
            buf.ok = false;
        }
        return *this;
    }

    constexpr inline JsonWriter& obj_end() noexcept {
        buf.put('}');
        if (depth > 0) {
            depth--;
            need_comma_stack[depth] = true;
        }
        return *this;
    }

    constexpr inline JsonWriter& str_buf(
        const char* key,
        const char* src,
        usize src_len
    ) noexcept {
        if (!key || !src)
            return *this;
        comma();
        buf.put('"').put(key).put("\":\"");
        buf.put_escaped(src, src_len);
        buf.put('"');
        return *this;
    }

    constexpr inline JsonWriter& end() noexcept {
        while (depth > 0) {
            obj_end();
        }
        buf.put('}');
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
