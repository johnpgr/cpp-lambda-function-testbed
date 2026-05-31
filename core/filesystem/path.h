#pragma once

#include "core.h"

struct MemoryArena;

enum class PathStyle : u8 {
    PathStyle_Unix,
    PathStyle_Windows,
    PathStyle_Native
};

struct Path {
    String8 header_string;
    i32 number_of_leading_slashes;
    b8 trailing_slash;
    String8* words;
    u32 word_count;

    // Parses a path zero-copy (pointing words into the input string).
    static Path parse(MemoryArena* arena, String8 input) noexcept;

    // Performs a deep copy of the Path structure and its strings into the
    // arena.
    Path copy(MemoryArena* arena) const noexcept;

    // Resolves "." and ".." components (path normalization).
    Path reduce(MemoryArena* arena) const noexcept;

    // Serializes a path into a flat String8 based on the requested style.
    String8 to_string(MemoryArena* arena, PathStyle style) const noexcept;

    // Combines two paths, automatically handling absolute/relative path
    // semantics.
    Path join(MemoryArena* arena, Path tail) const noexcept;
};
