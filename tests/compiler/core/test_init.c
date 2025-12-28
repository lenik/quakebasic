#include "../test_framework.h"

// Core compiler initialization and shutdown tests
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

TEST(compiler_architecture_info) {
    // Test all architecture info retrieval
    for (int i = 0; i < 8; i++) {
        arch_info_t* arch = compiler_get_arch_info(i);
        ASSERT(arch != NULL);
        ASSERT(arch->name != NULL);
        ASSERT(arch->word_size > 0);
        ASSERT(arch->pointer_size > 0);
        
        const char* name = compiler_get_target_name(i);
        ASSERT(name != NULL);
        ASSERT(strcmp(name, arch->name) == 0);
    }
}

TEST(compiler_invalid_architecture) {
    // Test invalid architecture handling
    arch_info_t* arch = compiler_get_arch_info(-1);
    ASSERT(arch == NULL);
    
    arch = compiler_get_arch_info(999);
    ASSERT(arch == NULL);
    
    const char* name = compiler_get_target_name(-1);
    ASSERT(strcmp(name, "Unknown") == 0);
}

void run_core_init_tests(void) {
    run_test_compiler_init_shutdown();
    run_test_compiler_architecture_info();
    run_test_compiler_invalid_architecture();
}
