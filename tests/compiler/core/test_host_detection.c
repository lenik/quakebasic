#include "../test_framework.h"

// Host architecture detection and compatibility tests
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

TEST(compiler_target_name_retrieval) {
    // Test target name retrieval for all architectures
    const char* expected_names[] = {
        "x86 Real Mode (16-bit)",
        "x86 Protected Mode (32-bit)",
        "x86 Long Mode (64-bit)",
        "ARM Thumb Mode",
        "ARM 32-bit Mode",
        "ARM 64-bit Mode",
        "RISC-V 32-bit",
        "RISC-V 64-bit"
    };
    
    for (int i = 0; i < 8; i++) {
        const char* name = compiler_get_target_name(i);
        ASSERT(name != NULL);
        ASSERT(strstr(name, expected_names[i]) != NULL || strcmp(name, expected_names[i]) == 0);
    }
}

TEST(compiler_architecture_properties) {
    // Test x86 Real Mode properties
    arch_info_t* arch = compiler_get_arch_info(COMPILER_TARGET_X86_REAL);
    ASSERT(arch != NULL);
    ASSERT(arch->word_size == 2); // 16-bit
    ASSERT(arch->pointer_size == 2);
    ASSERT(arch->little_endian == true);
    
    // Test x86 Protected Mode properties
    arch = compiler_get_arch_info(COMPILER_TARGET_X86_PROT);
    ASSERT(arch != NULL);
    ASSERT(arch->word_size == 4); // 32-bit
    ASSERT(arch->pointer_size == 4);
    ASSERT(arch->little_endian == true);
    
    // Test x86 Long Mode properties
    arch = compiler_get_arch_info(COMPILER_TARGET_X86_LONG);
    ASSERT(arch != NULL);
    ASSERT(arch->word_size == 8); // 64-bit
    ASSERT(arch->pointer_size == 8);
    ASSERT(arch->little_endian == true);
    
    // Test ARM 32-bit properties
    arch = compiler_get_arch_info(COMPILER_TARGET_ARM_ARM);
    ASSERT(arch != NULL);
    ASSERT(arch->word_size == 4); // 32-bit
    ASSERT(arch->pointer_size == 4);
    ASSERT(arch->little_endian == true);
    
    // Test ARM 64-bit properties
    arch = compiler_get_arch_info(COMPILER_TARGET_ARM64);
    ASSERT(arch != NULL);
    ASSERT(arch->word_size == 8); // 64-bit
    ASSERT(arch->pointer_size == 8);
    ASSERT(arch->little_endian == true);
}

void run_core_host_detection_tests(void) {
    run_test_compiler_host_architecture_detection();
    run_test_compiler_target_name_retrieval();
    run_test_compiler_architecture_properties();
}
