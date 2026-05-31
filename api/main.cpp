#include "core.h"
#include "platform/os.h"
#include "platform/files/files.h"
#include "platform/net/net.h"
#include "lambda/lambda.h"
#include "containers/http.h"
#include "containers/json.h"

// ============================================================================
// Unity Build Includes
// ============================================================================
#include "core/core.cpp"
#include "core/memory/arena.cpp"
#include "platform/entry.cpp"
#include "platform/net/net.cpp"
#include "lambda/lambda.cpp"

EXTERN_C void nomain_entry(
    UNUSED int argc,
    UNUSED char** argv,
    UNUSED char** envp
) {
    b8 quit = false;

    MemoryArena main_arena = arena_alloc(MiB(64));
    if (!main_arena.base) {
        core::printf("[Fatal] Failed to allocate memory arena.\n");
        core::exit(1);
    }

    const char* runtime_api = os::get_env("AWS_LAMBDA_RUNTIME_API");
    if (!runtime_api) {
        core::printf(
            "[Fatal] AWS_LAMBDA_RUNTIME_API environment variable is not defined.\n"
        );
        core::printf(
            "[Fatal] This custom runtime must be executed within the AWS Lambda environment.\n"
        );
        arena_release(&main_arena);
        core::exit(1);
    }

    auto init_status = lambda_init(&main_arena, runtime_api);
    if (!init_status) {
        core::printf("[Fatal] Failed to connect to AWS Lambda Runtime API: %s\n", err_str(init_status.error));
        arena_release(&main_arena);
        core::exit(1);
    }

    core::printf(
        "[Info] Freestanding ARM64 C++ Custom Runtime successfully initialized.\n"
    );
    core::printf("[Info] Entering Lambda invocation polling loop...\n");

    while (!quit) {
        usize scratch_pos = main_arena.used;

        auto event_res = lambda_next_event(&main_arena);
        if (!event_res) {
            core::printf("[Warning] Failed to poll next invocation event: %s\n", err_str(event_res.error));
            arena_pop(&main_arena, scratch_pos);
            continue;
        }

        LambdaEvent event = event_res.value;
        core::printf(
            "[Info] Received invocation: %s (payload: %d bytes)\n",
            (const char*)event.request_id.str,
            (i32)event.body.size
        );

        // ---- Build inner body JSON (using a stack fixed-size buffer) ----
        char body_storage[512];
        JsonWriter body = JsonWriter::create(body_storage, sizeof(body_storage));
        body.str("message", "Hello from freestanding ARM64 C++ Custom Runtime on AWS Lambda!")
            .str("requestId", (const char*)event.request_id.str)
            .num("payloadSize", (i32)event.body.size)
            .str("status", "success")
            .end();

        // ---- Build API Gateway Proxy response (using an arena-allocated builder) ----
        JsonWriter gateway_resp = JsonWriter::create(&main_arena, 1024);
        gateway_resp.num("statusCode", 200)
                    .obj_begin("headers")
                        .str("Content-Type", "application/json")
                        .str("X-Powered-By", "C++ Freestanding custom-runtime")
                    .obj_end()
                    .str_buf("body", body.c_str(), body.size())
                    .end();

        if (!body.is_ok() || !gateway_resp.is_ok()) {
            core::printf("[Error] JSON serialization failed (overflow detected).\n");
            arena_pop(&main_arena, scratch_pos);
            continue;
        }

        LambdaResponse response = {
            .status_code = 200,
            .body = gateway_resp.as_str8()
        };

        auto send_status = lambda_send_response(&main_arena, event.request_id, response);
        if (!send_status) {
            core::printf("[Error] Failed to send response: %s\n", err_str(send_status.error));
        } else {
            core::printf(
                "[Info] Successfully responded to invocation: %s\n",
                (const char*)event.request_id.str
            );
        }

        arena_pop(&main_arena, scratch_pos);
    }

    arena_release(&main_arena);
    core::exit(0);
}
