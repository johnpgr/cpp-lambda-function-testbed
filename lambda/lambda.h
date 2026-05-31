#ifndef LAMBDA_H
#define LAMBDA_H

#include "core.h"
#include "platform/net/net.h"

struct LambdaEvent {
    String8 request_id;
    String8 body;
};

struct LambdaResponse {
    i32 status_code;
    String8 body;
};

// Initializes connection to AWS Lambda Runtime API
Status lambda_init(MemoryArena* arena, const char* runtime_api_env) noexcept;

// Polls for the next invocation event from AWS Lambda (reuses socket connection)
Result<LambdaEvent> lambda_next_event(MemoryArena* arena) noexcept;

// Sends the response for a given request ID back to AWS Lambda
Status lambda_send_response(MemoryArena* arena, String8 request_id, LambdaResponse response) noexcept;

#endif // LAMBDA_H
