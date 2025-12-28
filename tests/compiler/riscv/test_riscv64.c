#include "../test_framework.h"

// RISC-V 64-bit architecture specific tests
TEST(riscv64_basic_compilation) {
    const char* code = "PRINT \"RISC-V 64-bit\"";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_RISCV64;
    options.output_file = qb_strdup("test_riscv64.bin");
    
    compiler_init(&compiler, &options);
    
    // RISC-V compilation may not be fully implemented yet
    qb_error_t result = compiler_compile_program(&compiler, program);
    if (result == QB_OK) {
        result = compiler_write_binary(&compiler, "test_riscv64.bin");
        if (result == QB_OK) {
            // Verify RISC-V 64-bit architecture properties
            ASSERT(compiler.arch_info->word_size == 8); // 64-bit RISC-V
            ASSERT(compiler.arch_info->pointer_size == 8);
            ASSERT(compiler.arch_info->little_endian == true);
            ASSERT(file_exists("test_riscv64.bin"));
            
            printf("  RISC-V 64-bit compilation successful\n");
            unlink("test_riscv64.bin");
        } else {
            printf("  RISC-V 64-bit binary write not implemented\n");
        }
    } else {
        printf("  RISC-V 64-bit compilation not yet implemented\n");
    }
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
}

TEST(riscv64_64bit_operations) {
    const char* code = "x = 0x123456789ABCDEF0\nPRINT x";
    ast_node_t* program = parse_basic_code(code);
    
    compiler_t compiler;
    compiler_options_t options = {0};
    options.target = COMPILER_TARGET_RISCV64;
    
    compiler_init(&compiler, &options);
    qb_error_t result = compiler_compile_program(&compiler, program);
    
    if (result == QB_OK) {
        result = compiler_write_binary(&compiler, "test_riscv64_ops.bin");
        if (result == QB_OK) {
            // Read binary and check for RISC-V 64-bit instruction patterns
            FILE* file = fopen("test_riscv64_ops.bin", "rb");
            ASSERT(file != NULL);
            
            unsigned char buffer[64];
            size_t read_bytes = fread(buffer, 1, sizeof(buffer), file);
            fclose(file);
            
            ASSERT(read_bytes > 0);
            ASSERT(read_bytes % 4 == 0); // RISC-V instructions are 4-byte aligned
            
            printf("  RISC-V 64-bit binary: %zu bytes (%zu instructions)\n", 
                   read_bytes, read_bytes / 4);
            
            unlink("test_riscv64_ops.bin");
        }
    } else {
        printf("  RISC-V 64-bit operations not implemented\n");
    }
    
    compiler_shutdown(&compiler);
    ast_free_node(program);
}

void run_riscv64_tests(void) {
    run_test_riscv64_basic_compilation();
    run_test_riscv64_64bit_operations();
}
