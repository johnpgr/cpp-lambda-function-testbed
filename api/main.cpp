#include "core.h"
#include "platform.h"
#include "lambda/lambda.h"

PlatformApi api = {};
EXTERN_C char** environ;

// Freestanding environment variable getter using environ global pointer
static inline const char* get_env_var(const char* name) noexcept {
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

MAIN {
    (void)argc;
    (void)argv;
    (void)envp;

    // 1. Initialize platform APIs
    platform_init(&api);

    // 2. Allocate main memory arena (64MB)
    MemoryArena main_arena = arena_alloc(Megabytes(64));
    if (!main_arena.base) {
        core::printf("[Fatal] Failed to allocate memory arena.\n");
        core::exit(1);
    }

    // 3. Read AWS Lambda Runtime API endpoint from environment
    const char* runtime_api = get_env_var("AWS_LAMBDA_RUNTIME_API");
    if (!runtime_api) {
        core::printf("[Fatal] AWS_LAMBDA_RUNTIME_API environment variable is not defined.\n");
        core::printf("[Fatal] This custom runtime must be executed within the AWS Lambda environment.\n");
        arena_release(&main_arena);
        core::exit(1);
    }

    // 4. Initialize connections to Lambda Runtime API
    if (!lambda_init(&main_arena, runtime_api)) {
        core::printf("[Fatal] Failed to connect to AWS Lambda Runtime API.\n");
        arena_release(&main_arena);
        core::exit(1);
    }

    core::printf("[Info] Freestanding ARM64 C++ Custom Runtime successfully initialized.\n");
    core::printf("[Info] Entering Lambda invocation polling loop...\n");

    // 5. Serverless Event Processing Loop
    while (!api.quit) {
        // Track the scratch position of the memory arena for this invocation
        usize scratch_pos = main_arena.used;

        LambdaEvent event = {};
        if (!lambda_next_event(&main_arena, &event)) {
            // Socket error or connection dropped, sleep/retry by looping
            arena_pop_to(&main_arena, scratch_pos);
            continue;
        }

        // ---- REQUEST PROCESSING LOGIC ----
        // Prepare a highly performant API Gateway Proxy response JSON string
        char gateway_resp_buf[2048];
        i32 gateway_len = core::snprintf(gateway_resp_buf, sizeof(gateway_resp_buf),
            "{"
            "\"statusCode\":200,"
            "\"headers\":{"
                "\"Content-Type\":\"application/json\","
                "\"X-Powered-By\":\"C++ Freestanding custom-runtime\""
            "},"
            "\"body\":\"{\\\"message\\\":\\\"Hello from freestanding ARM64 C++ Custom Runtime on AWS Lambda!\\\",\\\"requestId\\\":\\\"%s\\\",\\\"payloadSize\\\":%d,\\\"status\\\":\\\"success\\\"}\""
            "}",
            (const char*)event.request_id.str,
            (i32)event.body.size
        );

        LambdaResponse response = {};
        response.status_code = 200;
        response.body = str8((u8*)gateway_resp_buf, (usize)gateway_len);

        // ---- POST RESPONSE ----
        lambda_send_response(&main_arena, event.request_id, response);

        // ---- SCRATCH ARENA RECOVERY ----
        // Recovers all allocated bytes during this invocation, guaranteeing 0MB leakage
        arena_pop_to(&main_arena, scratch_pos);
    }

    // Clean up
    arena_release(&main_arena);
    core::exit(0);
}
