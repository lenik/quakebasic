#include "../test_framework.h"

// x86 Real Mode (16-bit) specific tests
TEST(x86_real_mode_basic_compilation) {
    const char* code = "PRINT \"x86 Real Mode\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_REAL;
    options.output_file = qb_strdup("test_x86real.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    // Write binary output
    result = compiler_write_binary(&compiler, "test_x86real.bin");
    ASSERT(result == QB_OK);
    
    // Verify architecture-specific properties
    ASSERT(compiler.arch_info->word_size == 2); // 16-bit
    ASSERT(compiler.arch_info->pointer_size == 2);
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_x86real.bin"));
    
    // Test host compatibility
    bool can_run = compiler_can_run_on_host(COMPILER_TARGET_X86_REAL);
    printf("  x86 Real Mode can run on host: %s\n", can_run ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_x86real.bin");
}

TEST(x86_real_mode_dos_compatibility) {
    const char* code = "x = 100\nPRINT \"DOS Program: \"; x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_REAL;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_dos.com");
    ASSERT(result == QB_OK);
    
    // Verify .COM file format properties
    struct stat st;
    stat("test_dos.com", &st);
    ASSERT(st.st_size > 0);
    ASSERT(st.st_size < 65536); // .COM files must be < 64KB
    
    printf("  DOS .COM file size: %ld bytes\n", st.st_size);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_dos.com");
}

TEST(x86_real_mode_16bit_instructions) {
    const char* code = "PRINT \"16-bit test\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_REAL;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_16bit.bin");
    ASSERT(result == QB_OK);
    
    // Read binary and check for 16-bit x86 instructions
    FILE* file = fopen("test_16bit.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[32];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    
    // Look for common 16-bit x86 patterns
    bool has_16bit_patterns = false;
    for (size_t i = 0; i < read_bytes - 1; i++) {
        // Check for MOV AX, immediate (B8 xx xx)
        if (buffer[i] == 0xB8) {
            has_16bit_patterns = true;
            break;
        }
        // Check for INT 21h (CD 21)
        if (buffer[i] == 0xCD && buffer[i+1] == 0x21) {
            has_16bit_patterns = true;
            break;
        }
    }
    
    printf("  Found 16-bit instruction patterns: %s\n", has_16bit_patterns ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_16bit.bin");
}

void run_x86_real_mode_tests(void) {
    run_test_x86_real_mode_basic_compilation();
    run_test_x86_real_mode_dos_compatibility();
    run_test_x86_real_mode_16bit_instructions();
}
