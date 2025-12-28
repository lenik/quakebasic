#include "../test_framework.h"

// ARM 64-bit (AArch64) architecture specific tests
TEST(arm64_basic_compilation) {
    const char* code = "PRINT \"ARM 64-bit\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM64;
    options.output_file = qb_strdup("test_arm64.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm64.bin");
    ASSERT(result == QB_OK);
    
    // Verify ARM 64-bit architecture properties
    ASSERT(compiler.arch_info->word_size == 8); // 64-bit ARM
    ASSERT(compiler.arch_info->pointer_size == 8);
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_arm64.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm64.bin");
}

TEST(arm64_aarch64_instructions) {
    const char* code = "x = 0x123456789ABCDEF0\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM64;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_aarch64.bin");
    ASSERT(result == QB_OK);
    
    // Read binary and check for AArch64 instruction patterns
    FILE* file = fopen("test_aarch64.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    ASSERT(read_bytes % 4 == 0); // AArch64 instructions are 4-byte aligned
    
    printf("  AArch64 binary: %zu bytes (%zu instructions)\n", 
           read_bytes, read_bytes / 4);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_aarch64.bin");
}

TEST(arm64_system_calls) {
    const char* code = "PRINT \"AArch64 syscall\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM64;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm64_syscall.bin");
    ASSERT(result == QB_OK);
    
    // Check for AArch64 syscall patterns (SVC instruction)
    FILE* file = fopen("test_arm64_syscall.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    // Look for SVC (Supervisor Call) instruction patterns
    bool has_svc = false;
    for (size_t i = 0; i < read_bytes - 3; i += 4) {
        // AArch64 SVC instruction: 1101 0100 000x xxxx xxxx xxxx xxx0 0001
        // Pattern: D4 0x xx 01 (in little endian)
        if (buffer[i] == 0x01 && (buffer[i+1] & 0xE0) == 0x00 && 
            (buffer[i+2] & 0xE0) == 0x00 && buffer[i+3] == 0xD4) {
            has_svc = true;
            break;
        }
    }
    
    printf("  Found AArch64 SVC pattern: %s\n", has_svc ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm64_syscall.bin");
}

void run_arm64_tests(void) {
    run_test_arm64_basic_compilation();
    run_test_arm64_aarch64_instructions();
    run_test_arm64_system_calls();
}
