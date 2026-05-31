#include "core.h"
#include "platform/os.h"
#include "platform/files/files.h"
#include "platform/net/net.h"
#include "lambda/lambda.h"
#include "containers/http.h"
#include "containers/json.h"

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
            "[Fatal] AWS_LAMBDA_RUNTIME_API environment variable is not "
            "defined.\n"
        );
        core::printf(
            "[Fatal] This custom runtime must be executed within the AWS "
            "Lambda environment.\n"
        );
        arena_release(&main_arena);
        core::exit(1);
    }

    if (!lambda_init(&main_arena, runtime_api)) {
        core::printf("[Fatal] Failed to connect to AWS Lambda Runtime API.\n");
        arena_release(&main_arena);
        core::exit(1);
    }

    core::printf(
        "[Info] Freestanding ARM64 C++ Custom Runtime successfully "
        "initialized.\n"
    );
    core::printf("[Info] Entering Lambda invocation polling loop...\n");

    while (!quit) {
        usize scratch_pos = main_arena.used;

        LambdaEvent event = {};
        if (!lambda_next_event(&main_arena, &event)) {
            arena_pop(&main_arena, scratch_pos);
            continue;
        }

        core::printf(
            "[Info] Received invocation: %s (payload: %d bytes)\n",
            (const char*)event.request_id.str,
            (i32)event.body.size
        );

        // ---- Build inner body JSON ----
        char body[512];
        JSON_BEGIN(body);
        JSON_STR(
            body,
            "message",
            "Hello from freestanding ARM64 C++ Custom Runtime on AWS Lambda!"
        );
        JSON_STR(body, "requestId", (const char*)event.request_id.str);
        JSON_INT(body, "payloadSize", (i32)event.body.size);
        JSON_STR(body, "status", "success");
        JSON_END(body);

        // ---- Build API Gateway Proxy response ----
        char gateway_resp_buf[2048];
        JSON_BEGIN(gateway_resp_buf);
        JSON_INT(gateway_resp_buf, "statusCode", 200);
        JSON_OBJ_BEGIN(gateway_resp_buf, "headers");
        JSON_STR(gateway_resp_buf, "Content-Type", "application/json");
        JSON_STR(
            gateway_resp_buf,
            "X-Powered-By",
            "C++ Freestanding custom-runtime"
        );
        JSON_OBJ_END(gateway_resp_buf);
        JSON_STR_BUF(gateway_resp_buf, "body", body, JSON_LEN(body));
        JSON_END(gateway_resp_buf);

        LambdaResponse response = {
            .status_code = 200,
            .body = str8((u8*)gateway_resp_buf, (usize)JSON_LEN(gateway_resp_buf))
        };

        lambda_send_response(&main_arena, event.request_id, response);

        core::printf(
            "[Info] Successfully responded to invocation: %s\n",
            (const char*)event.request_id.str
        );

        arena_pop(&main_arena, scratch_pos);
    }

    arena_release(&main_arena);
    core::exit(0);
}
