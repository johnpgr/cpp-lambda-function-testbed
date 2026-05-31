extern "C" char** environ = nullptr;

#if defined(__aarch64__)
__asm__(".global _start\n"
        "_start:\n"
        "ldr x0, [sp]\n"           // argc
        "add x1, sp, #8\n"         // argv = sp + 8
        "add x2, x0, #1\n"         // argc + 1
        "add x2, x1, x2, lsl #3\n" // envp = argv + (argc + 1) * 8
        "adrp x3, environ\n"
        "str x2, [x3, #:lo12:environ]\n"
        "bl nomain_entry\n");
#else
#error                                                                         \
    "This Lambda function backend exclusively targets ARM64 / AArch64 architectures."
#endif
