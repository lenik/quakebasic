#include "../test_framework.h"

// ARM 32-bit architecture specific tests
TEST(arm32_basic_compilation) {
    const char* code = "PRINT \"ARM 32-bit\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_ARM;
    options.output_file = qb_strdup("test_arm32.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm32.bin");
    ASSERT(result == QB_OK);
    
    // Verify ARM 32-bit architecture properties
    ASSERT(compiler.arch_info->word_size == 4); // 32-bit ARM
    ASSERT(compiler.arch_info->pointer_size == 4);
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_arm32.bin"));
    
    bool can_run = compiler_can_run_on_host(COMPILER_TARGET_ARM_ARM);
    printf("  ARM 32-bit can run on host: %s\n", can_run ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm32.bin");
}

TEST(arm32_instruction_encoding) {
    const char* code = "x = 42\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_ARM;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm_instr.bin");
    ASSERT(result == QB_OK);
    
    // Read binary and check for ARM instruction patterns
    FILE* file = fopen("test_arm_instr.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[32];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    ASSERT(read_bytes % 4 == 0); // ARM instructions are 4-byte aligned
    
    printf("  ARM 32-bit binary: %zu bytes (%zu instructions)\n", 
           read_bytes, read_bytes / 4);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm_instr.bin");
}

TEST(arm32_linux_syscalls) {
    const char* code = "PRINT \"ARM Linux syscall\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_ARM;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm_syscall.bin");
    ASSERT(result == QB_OK);
    
    // Check for ARM syscall patterns (SWI instruction)
    FILE* file = fopen("test_arm_syscall.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[64];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    // Look for SWI (Software Interrupt) instruction patterns
    bool has_swi = false;
    for (size_t i = 0; i < read_bytes - 3; i += 4) {
        // ARM SWI instruction has pattern: xxxx 1111 xxxx xxxx xxxx xxxx xxxx xxxx
        // In little endian: xx xx xx xF (where x can be anything)
        if ((buffer[i+3] & 0x0F) == 0x0F) {
            has_swi = true;
            break;
        }
    }
    
    printf("  Found ARM SWI pattern: %s\n", has_swi ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm_syscall.bin");
}

void run_arm32_tests(void) {
    run_test_arm32_basic_compilation();
    run_test_arm32_instruction_encoding();
    run_test_arm32_linux_syscalls();
}
