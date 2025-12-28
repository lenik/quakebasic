#include "../test_framework.h"

// ARM Thumb mode specific tests
TEST(arm_thumb_basic_compilation) {
    const char* code = "PRINT \"ARM Thumb\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_THUMB;
    options.output_file = qb_strdup("test_thumb.bin");
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_thumb.bin");
    ASSERT(result == QB_OK);
    
    // Verify ARM Thumb architecture properties
    ASSERT(compiler.arch_info->word_size == 2); // 16-bit Thumb instructions
    ASSERT(compiler.arch_info->pointer_size == 4); // But 32-bit pointers
    ASSERT(compiler.arch_info->little_endian == true);
    ASSERT(file_exists("test_thumb.bin"));
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_thumb.bin");
}

TEST(arm_thumb_instruction_density) {
    const char* code = "x = 1\ny = 2\nz = x + y\nPRINT z";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_ARM_THUMB;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    ASSERT(result == QB_OK);
    
    result = compiler_write_binary(&compiler, "test_thumb_dense.bin");
    ASSERT(result == QB_OK);
    
    // Thumb instructions should be more compact than ARM
    struct stat st;
    stat("test_thumb_dense.bin", &st);
    ASSERT(st.st_size > 0);
    
    printf("  Thumb code density: %ld bytes\n", st.st_size);
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
    unlink("test_thumb_dense.bin");
}

void run_arm_thumb_tests(void) {
    run_test_arm_thumb_basic_compilation();
    run_test_arm_thumb_instruction_density();
}
