#include "../test_framework.h"

// x86 Long Mode (64-bit) specific tests
TEST(x86_long_mode_basic_compilation) {
    const char* code = "PRINT \"x86 Long Mode\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_x86long.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_x86long.bin");
    ASSERT(result == QB_OK);
    
    // Verify 64-bit architecture properties
    ASSERT(compiler.arch_info->word_size == 8); // 64-bit
    ASSERT(compiler.arch_info->pointer_size == 8);
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_x86long.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_x86long.bin");
}

TEST(x86_long_mode_64bit_instructions) {
    const char* code = "x = 0x123456789ABCDEF0\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_64bit.bin");
    ASSERT(result == QB_OK);
    
    // Read binary and check for 64-bit x86 instructions
    FILE* file = fopen("test_64bit.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    
    // Look for REX prefixes (0x40-0x4F) indicating 64-bit operations
    bool has_rex_prefix = false;
    for (size_t i = 0; i < read_bytes; i++) {
        if (buffer[i] >= 0x40 && buffer[i] <= 0x4F) {
            has_rex_prefix = true;
            break;
        }
    }
    
    printf("  Found REX prefix (64-bit): %s\n", has_rex_prefix ? "YES" : "NO");
    printf("  Generated 64-bit binary: %zu bytes\n", read_bytes);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_64bit.bin");
}

TEST(x86_long_mode_syscall_instruction) {
    const char* code = "PRINT \"Syscall test\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_syscall64.bin");
    ASSERT(result == QB_OK);
    
    // Check for x86-64 SYSCALL instruction (0x0F 0x05)
    FILE* file = fopen("test_syscall64.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    bool has_syscall = false;
    for (size_t i = 0; i < read_bytes - 1; i++) {
        if (buffer[i] == 0x0F && buffer[i+1] == 0x05) {
            has_syscall = true;
            break;
        }
    }
    
    ASSERT(has_syscall); // Should have SYSCALL instruction
    printf("  Found SYSCALL instruction: %s\n", has_syscall ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_syscall64.bin");
}

TEST(x86_long_mode_register_usage) {
    const char* code = "a = 1\nb = 2\nc = 3\nd = 4\nPRINT a + b + c + d";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_registers.bin");
    ASSERT(result == QB_OK);
    
    // Verify binary was generated for register-heavy code
    struct stat st;
    stat("test_registers.bin", &st);
    ASSERT(st.st_size > 0);
    printf("  Multi-variable binary: %ld bytes\n", st.st_size);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_registers.bin");
}

void run_x86_long_mode_tests(void) {
    run_test_x86_long_mode_basic_compilation();
    run_test_x86_long_mode_64bit_instructions();
    run_test_x86_long_mode_syscall_instruction();
    run_test_x86_long_mode_register_usage();
}
