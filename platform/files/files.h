#ifndef FILES_H
#define FILES_H

#include "core.h"

namespace files {
    String8 read_entire_file(MemoryArena* arena, Path filepath) noexcept;
    b8 write_entire_file(const char* filepath, const void* data, usize size) noexcept;
} // namespace files

#endif // FILES_H
