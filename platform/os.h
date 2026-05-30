#ifndef OS_H
#define OS_H

#include "core.h"

EXTERN_C char** environ;

namespace os {
    inline const char* get_env(const char* name) noexcept {
        if (!environ || !name) return nullptr;
        usize name_len = core::strlen(name);
        for (char** env = environ; *env != nullptr; ++env) {
            char* entry = *env;
            b8 match = true;
            for (usize i = 0; i < name_len; ++i) {
                if (entry[i] != name[i]) {
                    match = false;
                    break;
                }
            }
            if (match && entry[name_len] == '=') {
                return entry + name_len + 1;
            }
        }
        return nullptr;
    }
} // namespace os

#endif // OS_H
