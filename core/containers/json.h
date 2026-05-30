#ifndef CORE_JSON_H
#define CORE_JSON_H

#include "core.h"

// ============================================================================
// JSON Builder Macros
// ============================================================================
// Zero-allocation JSON builder that writes into a fixed-size char buffer.
// Automatically handles commas between entries and nested objects.
//
// Usage:
//   char js[1024];
//   JSON_BEGIN(js);
//     JSON_STR(js, "name",    "freestanding-runtime");
//     JSON_INT(js, "status",  200);
//     JSON_OBJ_BEGIN(js, "headers");
//       JSON_STR(js, "Content-Type", "application/json");
//     JSON_OBJ_END(js);
//     JSON_RAW(js, "verbose", "true");
//   JSON_END(js);
//   // JSON_LEN(js) gives the total written length

// Internal: write a single char if room remains
#define _JSON_PUTC(buf, c) \
    do { \
        if (_json_##buf##_pos + 1 < sizeof(buf)) { \
            (buf)[_json_##buf##_pos++] = (c); \
        } \
    } while(0)

// Internal: write a raw C-string (no quoting) if room remains
#define _JSON_PUTS(buf, s) \
    do { \
        const char* _js = (s); \
        usize _jl = core::strlen(_js); \
        if (_json_##buf##_pos + _jl < sizeof(buf)) { \
            core::memcpy((buf) + _json_##buf##_pos, _js, _jl); \
            _json_##buf##_pos += _jl; \
        } \
    } while(0)

// Internal: write a comma if we're not the first entry at this nesting level
#define _JSON_COMMA(buf) \
    do { \
        if (_json_##buf##_need_comma) { \
            _JSON_PUTC(buf, ','); \
        } \
        _json_##buf##_need_comma = true; \
    } while(0)

// Internal: write a JSON-escaped string (handles \ and " inside values)
#define _JSON_PUTS_ESCAPED(buf, s) \
    do { \
        const char* _jes = (s); \
        while (*_jes && _json_##buf##_pos + 2 < sizeof(buf)) { \
            if (*_jes == '"' || *_jes == '\\') { \
                (buf)[_json_##buf##_pos++] = '\\'; \
            } \
            (buf)[_json_##buf##_pos++] = *_jes++; \
        } \
    } while(0)

// ---- Public API ----

// Start a root JSON object
#define JSON_BEGIN(buf) \
    usize _json_##buf##_pos = 0; \
    b8    _json_##buf##_need_comma = false; \
    _JSON_PUTC(buf, '{')

// Close the root JSON object and null-terminate
#define JSON_END(buf) \
    do { \
        _JSON_PUTC(buf, '}'); \
        (buf)[_json_##buf##_pos] = '\0'; \
    } while(0)

// Add "key":"value" (string value is JSON-escaped)
#define JSON_STR(buf, key, value) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS_ESCAPED(buf, value); \
        _JSON_PUTC(buf, '"'); \
    } while(0)

// Add "key":integer
#define JSON_INT(buf, key, value) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        usize _ji_rem = sizeof(buf) - _json_##buf##_pos; \
        i32 _ji_w = core::snprintf((buf) + _json_##buf##_pos, _ji_rem, "%d", (i32)(value)); \
        if (_ji_w > 0) _json_##buf##_pos += (usize)_ji_w; \
    } while(0)

// Add "key":raw_value (no quoting — use for booleans, numbers, nested JSON strings)
#define JSON_RAW(buf, key, value) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        _JSON_PUTS(buf, value); \
    } while(0)

// Add "key":<printf-formatted value> (no quoting on the result)
#define JSON_FMT(buf, key, fmt, ...) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        usize _jf_rem = sizeof(buf) - _json_##buf##_pos; \
        i32 _jf_w = core::snprintf((buf) + _json_##buf##_pos, _jf_rem, fmt, __VA_ARGS__); \
        if (_jf_w > 0) _json_##buf##_pos += (usize)_jf_w; \
    } while(0)

// Add "key":"<printf-formatted value>" (quoted + escaped result)
#define JSON_STR_FMT(buf, key, fmt, ...) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        _JSON_PUTC(buf, '"'); \
        /* format into a temp region, then escape-copy into buf */ \
        char _jsf_tmp[512]; \
        i32 _jsf_w = core::snprintf(_jsf_tmp, sizeof(_jsf_tmp), fmt, __VA_ARGS__); \
        if (_jsf_w > 0) { \
            _jsf_tmp[_jsf_w] = '\0'; \
            _JSON_PUTS_ESCAPED(buf, _jsf_tmp); \
        } \
        _JSON_PUTC(buf, '"'); \
    } while(0)

// Open a nested object: "key":{
#define JSON_OBJ_BEGIN(buf, key) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        _JSON_PUTC(buf, '{'); \
        _json_##buf##_need_comma = false; \
    } while(0)

// Close a nested object: }
#define JSON_OBJ_END(buf) \
    do { \
        _JSON_PUTC(buf, '}'); \
        _json_##buf##_need_comma = true; \
    } while(0)

// Embed another JSON buffer as a string value: "key":"<escaped contents of src>"
#define JSON_STR_BUF(buf, key, src, src_len) \
    do { \
        _JSON_COMMA(buf); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTS(buf, key); \
        _JSON_PUTC(buf, '"'); \
        _JSON_PUTC(buf, ':'); \
        _JSON_PUTC(buf, '"'); \
        /* escape-copy from the source buffer */ \
        for (usize _jsb_i = 0; _jsb_i < (usize)(src_len) && _json_##buf##_pos + 2 < sizeof(buf); ++_jsb_i) { \
            char _jsb_c = (src)[_jsb_i]; \
            if (_jsb_c == '"' || _jsb_c == '\\') { \
                (buf)[_json_##buf##_pos++] = '\\'; \
            } \
            (buf)[_json_##buf##_pos++] = _jsb_c; \
        } \
        _JSON_PUTC(buf, '"'); \
    } while(0)

// Total bytes written (excluding null terminator)
#define JSON_LEN(buf) (_json_##buf##_pos)

#endif // CORE_JSON_H
