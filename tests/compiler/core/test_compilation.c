#include "../test_framework.h"

// Core compilation functionality tests
TEST(compiler_simple_print) {
    const char* code = "PRINT \"Hello World\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_print.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    // Write binary output
    result = compiler_write_binary(&compiler, "test_print.bin");
    ASSERT(result == QB_OK);
    
    // Check that binary file was created
    ASSERT(file_exists("test_print.bin"));
    
    // Verify binary contains x86-64 machine code
    FILE* file = fopen("test_print.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[16];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    // Check for x86-64 syscall instruction (0x0F 0x05)
    bool has_syscall = false;
    for (size_t i = 0; i < read_bytes - 1; i++) {
        if (buffer[i] == 0x0F && buffer[i+1] == 0x05) {
            has_syscall = true;
            break;
        }
    }
    ASSERT(has_syscall);
    
    // Test host architecture compatibility
    bool can_run = compiler_can_run_on_host(options.target);
    printf("  Binary can run on host: %s\n", can_run ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_print.bin");
}

TEST(compiler_variable_assignment) {
    const char* code = "x = 42\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_assignment.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    // Write binary output
    result = compiler_write_binary(&compiler, "test_assignment.bin");
    ASSERT(result == QB_OK);
    
    // Check that binary file was created
    ASSERT(file_exists("test_assignment.bin"));
    
    // Verify binary contains machine code
    FILE* file = fopen("test_assignment.bin", "rb");
    ASSERT(file != NULL);
    
    unsigned char buffer[8];
    size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    
    ASSERT(read_bytes > 0);
    printf("  Generated %zu bytes of binary code\n", read_bytes);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_assignment.bin");
}

TEST(compiler_arithmetic_expression) {
    const char* code = "PRINT 10 + 20 * 3";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_arithmetic.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    // Write binary output
    result = compiler_write_binary(&compiler, "test_arithmetic.bin");
    ASSERT(result == QB_OK);
    
    // Check that binary file was created
    ASSERT(file_exists("test_arithmetic.bin"));
    
    // Verify binary size is reasonable
    struct stat st;
    stat("test_arithmetic.bin", &st);
    ASSERT(st.st_size > 0);
    printf("  Arithmetic expression binary: %ld bytes\n", st.st_size);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arithmetic.bin");
}

TEST(compiler_multiple_statements) {
    const char* code = "PRINT \"Start\"\nx = 5\ny = 10\nPRINT x + y\nPRINT \"End\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_multiple.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    // Write binary output
    result = compiler_write_binary(&compiler, "test_multiple.bin");
    ASSERT(result == QB_OK);
    
    // Check that binary file was created
    ASSERT(file_exists("test_multiple.bin"));
    
    // Verify binary contains multiple statements worth of code
    struct stat st;
    stat("test_multiple.bin", &st);
    ASSERT(st.st_size > 50); // Should be larger than simple programs
    printf("  Multiple statements binary: %ld bytes\n", st.st_size);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_multiple.bin");
}

TEST(compiler_error_handling) {
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    
    // Test invalid program
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, NULL);
    ASSERT(result != QB_OK);
    ASSERT(compiler.had_error == true);
    ASSERT(compiler.error_message != NULL);
    
    printf("  Error handling test: %s\n", compiler.error_message);
    
    compiler_shutdown(&compiler);
}

void run_core_compilation_tests(void) {
    run_test_compiler_simple_print();
    run_test_compiler_variable_assignment();
    run_test_compiler_arithmetic_expression();
    run_test_compiler_multiple_statements();
    run_test_compiler_error_handling();
}
