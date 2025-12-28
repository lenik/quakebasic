#include "test_framework.h"

// Global test counters
int tests_run = 0;
int tests_passed = 0;

// Architecture test runners
extern void run_core_tests(void);
extern void run_x86_tests(void);
extern void run_arm_tests(void);
extern void run_riscv_tests(void);

int main(void) {
    printf("QuakeBasic Compiler Test Suite\n");
    printf("==============================\n");
    printf("Comprehensive Multi-Architecture Binary Compilation Tests\n\n");
    
    // Run core functionality tests
    run_core_tests();
    
    // Run architecture-specific tests
    run_x86_tests();
    run_arm_tests();
    run_riscv_tests();
    
    // Final summary
    printf("\n==============================\n");
    printf("Test Suite Summary\n");
    printf("==============================\n");
    printf("Tests run: %d\n", tests_run);
    printf("Tests passed: %d\n", tests_passed);
    
    if (tests_run == tests_passed) {
        printf("✅ ALL TESTS PASSED!\n");
        printf("\nDirect binary compilation system validated across:\n");
        printf("  - Core compiler functionality\n");
        printf("  - x86 Real/Protected/Long modes\n");
        printf("  - ARM 32-bit/Thumb/64-bit variants\n");
        printf("  - RISC-V 32-bit/64-bit architectures\n");
        printf("  - Code buffer management\n");
        printf("  - Host architecture detection\n");
        printf("  - Error handling and validation\n");
        return 0;
    } else {
        printf("❌ %d TESTS FAILED!\n", tests_run - tests_passed);
        return 1;
    }
}
