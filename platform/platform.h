#ifndef PLATFORM_H
#define PLATFORM_H

#include "core.h"
#include "files/files.h"
#include "net/net.h"

// ============================================================================
// Central Platform API Definition for Backend Systems
// ============================================================================
typedef struct PlatformApi {
    b8 quit;
    FsApi fs;
    NetApi net;
} PlatformApi;

// Global instance definition
extern PlatformApi api;

// ============================================================================
// Global functions
// ============================================================================
EXTERN_C void platform_init(PlatformApi* api) noexcept;

#endif // PLATFORM_H
