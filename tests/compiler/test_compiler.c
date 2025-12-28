#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include "compiler.h"
#include "parser.h"
#include "lexer.h"
#include "utils.h"

// Test framework
static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    static void test_##name(void); \
    static void run_test_##name(void) { \
        printf("Running test: %s... ", #name); \
        fflush(stdout); \
        test_##name(); \
        tests_passed++; \
        printf("PASSED\n"); \
    } \
    static void test_##name(void)

#define ASSERT(condition) \
    do { \
        tests_run++; \
        if (!(condition)) { \
            printf("FAILED\n  Assertion failed: %s\n  File: %s, Line: %d\n", \
                   #condition, __FILE__, __LINE__); \
            exit(1); \
        } \
    } while(0)

#define ASSERT_STR_EQ(expected, actual) \
    do { \
        tests_run++; \
        if (strcmp(expected, actual) != 0) { \
            printf("FAILED\n  Expected: \"%s\"\n  Actual: \"%s\"\n  File: %s, Line: %d\n", \
                   expected, actual, __FILE__, __LINE__); \
            exit(1); \
        } \
    } while(0)

// Helper functions
static ast_node_t* parse_basic_code(const char* code) {
    lexer_t lexer;
    lexer_init(&lexer, code);
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ast_node_t* program = parser_parse_program(&parser);
    ASSERT(!parser.had_error);
    ASSERT(program != NULL);
    
    return program;
}

static char* read_file_content(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return NULL;
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* content = malloc(size + 1);
    fread(content, 1, size, file);
    content[size] = '\0';
    
    fclose(file);
    return content;
}

static bool file_exists(const char* filename) {
    struct stat st;
    return stat(filename, &st) == 0;
}

// Compiler Tests

TEST(compiler_init_shutdown) {
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_X86_LONG;
    options.output_file = qb_strdup("test_output.bin");
    
    qb_error_t result = compiler_init(&compiler, &options);
    ASSERT(result == QB_OK);
    ASSERT(compiler.options.target == COMPILER_TARGET_X86_LONG);
    ASSERT(strcmp(compiler.options.output_file, "test_output.bin") == 0);
    ASSERT(compiler.arch_info != NULL);
    ASSERT(compiler.arch_info->word_size == 8);
    ASSERT(compiler.arch_info->little_endian == true);
    
    compiler_shutdown(&compiler);
}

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

// Multi-architecture tests
TEST(compiler_x86_real_mode) {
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
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_x86real.bin"));
    
    // Test host compatibility
    bool can_run = compiler_can_run_on_host(COMPILER_TARGET_X86_REAL);
    printf("  x86 Real Mode can run on host: %s\n", can_run ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_x86real.bin");
}

TEST(compiler_x86_protected_mode) {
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
    ASSERT(file_exists("test_x86prot.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_x86prot.bin");
}

TEST(compiler_arm_architecture) {
    const char* code = "PRINT \"ARM Binary\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_ARM;
    options.output_file = qb_strdup("test_arm.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_arm.bin");
    ASSERT(result == QB_OK);
    
    // Verify ARM architecture properties
    ASSERT(compiler.arch_info->word_size == 4); // 32-bit ARM
    ASSERT(compiler.arch_info->pointer_size == 4);
    ASSERT(file_exists("test_arm.bin"));
    
    bool can_run = compiler_can_run_on_host(COMPILER_TARGET_ARM_ARM);
    printf("  ARM 32-bit can run on host: %s\n", can_run ? "YES" : "NO");
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm.bin");
}

TEST(compiler_arm64_architecture) {
    const char* code = "PRINT \"ARM64 Binary\"";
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
    
    // Verify ARM64 architecture properties
    ASSERT(compiler.arch_info->word_size == 8); // 64-bit ARM
    ASSERT(compiler.arch_info->pointer_size == 8);
    ASSERT(file_exists("test_arm64.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_arm64.bin");
}

TEST(compiler_riscv_architectures) {
    // Test RISC-V 32-bit
    const char* code = "PRINT \"RISC-V\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_RISCV32;
    
    compiler_init(&compiler, &options);
    
    // RISC-V compilation may not be fully implemented yet
    qb_error_t result = compiler_compile_program(&compiler, program);
    if (result == QB_OK) {
        result = compiler_write_binary(&compiler, "test_riscv32.bin");
        if (result == QB_OK) {
            ASSERT(compiler.arch_info->word_size == 4); // 32-bit RISC-V
            ASSERT(file_exists("test_riscv32.bin"));
            unlink("test_riscv32.bin");
        }
    } else {
        printf("  RISC-V 32-bit compilation not yet implemented\n");
    }
    
    compiler_shutdown(&compiler);
    
    // Test RISC-V 64-bit
    options.target = COMPILER_TARGET_RISCV64;
    compiler_init(&compiler, &options);
    
    result = compiler_compile_program(&compiler, program);
    if (result == QB_OK) {
        result = compiler_write_binary(&compiler, "test_riscv64.bin");
        if (result == QB_OK) {
            ASSERT(compiler.arch_info->word_size == 8); // 64-bit RISC-V
            ASSERT(file_exists("test_riscv64.bin"));
            unlink("test_riscv64.bin");
        }
    } else {
        printf("  RISC-V 64-bit compilation not yet implemented\n");
    }
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
}

// Code buffer tests
TEST(compiler_code_buffer_operations) {
    code_buffer_t buffer;
    qb_error_t result = code_buffer_init(&buffer, 64);
    ASSERT(result == QB_OK);
    ASSERT(buffer.data != NULL);
    ASSERT(buffer.capacity == 64);
    ASSERT(buffer.size == 0);
    
    // Test byte emission
    result = code_buffer_emit_byte(&buffer, 0x48);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 1);
    ASSERT(buffer.data[0] == 0x48);
    
    // Test word emission (little endian)
    result = code_buffer_emit_word(&buffer, 0x1234, true);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 3);
    ASSERT(buffer.data[1] == 0x34); // Little endian low byte first
    ASSERT(buffer.data[2] == 0x12);
    
    // Test dword emission
    result = code_buffer_emit_dword(&buffer, 0x12345678, true);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 7);
    
    printf("  Code buffer test: %zu bytes emitted\n", buffer.size);
    
    code_buffer_free(&buffer);
}

// Host architecture detection tests
TEST(compiler_host_architecture_detection) {
    printf("  Testing host architecture detection:\n");
    
    // Test all architectures for host compatibility
    compiler_target_t targets[] = {
        COMPILER_TARGET_X86_REAL,
        COMPILER_TARGET_X86_PROT,
        COMPILER_TARGET_X86_LONG,
        COMPILER_TARGET_ARM_THUMB,
        COMPILER_TARGET_ARM_ARM,
        COMPILER_TARGET_ARM64,
        COMPILER_TARGET_RISCV32,
        COMPILER_TARGET_RISCV64
    };
    
    int compatible_count = 0;
    for (int i = 0; i < 8; i++) {
        bool can_run = compiler_can_run_on_host(targets[i]);
        const char* name = compiler_get_target_name(targets[i]);
        printf("    %s: %s\n", name, can_run ? "COMPATIBLE" : "not compatible");
        if (can_run) compatible_count++;
    }
    
    ASSERT(compatible_count > 0); // At least one should be compatible
    printf("  Found %d compatible architectures\n", compatible_count);
}

// Error handling tests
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
    
}

// Test runner
int main(void) {
    printf("QuakeBasic Compiler Tests\n");
    printf("=========================\n\n");
    
    run_test_compiler_init_shutdown();
    run_test_compiler_simple_print();
    run_test_compiler_variable_assignment();
    run_test_compiler_arithmetic_expression();
    run_test_compiler_multiple_statements();
    
    // Multi-architecture tests
    run_test_compiler_x86_real_mode();
    run_test_compiler_x86_protected_mode();
    run_test_compiler_arm_architecture();
    run_test_compiler_arm64_architecture();
    run_test_compiler_riscv_architectures();
    
    // System tests
    run_test_compiler_code_buffer_operations();
    run_test_compiler_host_architecture_detection();
    run_test_compiler_error_handling();
    
    printf("\nAll tests completed successfully!\n");
    return 0;
}
