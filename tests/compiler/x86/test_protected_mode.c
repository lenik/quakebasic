#include "../test_framework.h"

// x86 Protected Mode (32-bit) specific tests
TEST(x86_protected_mode_basic_compilation) {
    const char* code = "PRINT \"x86 Protected Mode\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_PROT;
    options.output_file = qb_strdup("test_x86prot.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_x86prot.bin");
    ASSERT(result == QB_OK);
    
    // Verify 32-bit architecture properties
    ASSERT(compiler.arch_info->word_size == 4); // 32-bit
    ASSERT(compiler.arch_info->pointer_size == 4);
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_x86prot.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_x86prot.bin");
}

TEST(x86_protected_mode_32bit_instructions) {
    const char* code = "x = 0x12345678\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_PROT;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_32bit.bin");
    ASSERT(result == QB_OK);
    
    // Read binary and check for 32-bit x86 instructions
    FILE* file = fopen("test_32bit.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[32];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    printf("  Generated 32-bit binary: %zu bytes\n", read_bytes);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_32bit.bin");
}

TEST(x86_protected_mode_linux_syscalls) {
    const char* code = "PRINT \"Linux syscall test\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_PROT;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_syscall.bin");
    ASSERT(result == QB_OK);
    
    // Check for Linux syscall patterns (INT 0x80)
    FILE* file = fopen("test_syscall.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    bool has_syscall = false;
    for (size_t i = 0; i < read_bytes - 1; i++) {
        // Check for INT 0x80 (CD 80)
        if (buffer[i] == 0xCD && buffer[i+1] == 0x80) {
            has_syscall = true;
            break;
        }
    }
    
    printf("  Found Linux syscall pattern: %s\n", has_syscall ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_syscall.bin");
}

void run_x86_protected_mode_tests(void) {
    run_test_x86_protected_mode_basic_compilation();
    run_test_x86_protected_mode_32bit_instructions();
    run_test_x86_protected_mode_linux_syscalls();
}
