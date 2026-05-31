#ifndef CORE_ERROR_H
#define CORE_ERROR_H

#include "core.h"

enum struct Err : u8 {
    None = 0,
    SocketFailed,
    ConnectionDropped,
    SendFailed,
    RecvFailed,
    BufferOverflow,
    MissingEnvVar,
    ArenaOOM,
    MalformedResponse,
    Timeout,
};

inline const char* err_str(Err e) noexcept {
    switch (e) {
        case Err::None:              return "None";
        case Err::SocketFailed:      return "SocketCreationFailed";
        case Err::ConnectionDropped: return "ConnectionDropped";
        case Err::SendFailed:        return "SendFailed";
        case Err::RecvFailed:        return "RecvFailed";
        case Err::BufferOverflow:    return "BufferOverflow";
        case Err::MissingEnvVar:     return "MissingEnvVar";
        case Err::ArenaOOM:          return "ArenaOOM";
        case Err::MalformedResponse: return "MalformedResponse";
        case Err::Timeout:           return "Timeout";
    }
    return "UnknownError";
}

template<typename T>
struct Result {
    T value;
    Err error;

    inline b8 ok() const noexcept { return error == Err::None; }
    inline operator b8() const noexcept { return ok(); }
};

// Convenience type for operations returning status only
using Status = Result<u8>;

inline Status success() noexcept { return {.value = 0, .error = Err::None}; }
inline Status failure(Err e) noexcept { return {.value = 0, .error = e}; }

#endif // CORE_ERROR_H
