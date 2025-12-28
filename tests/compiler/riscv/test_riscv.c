#include "../test_framework.h"

// RISC-V architecture test runner - includes all RISC-V variant tests
extern void run_riscv32_tests(void);
extern void run_riscv64_tests(void);

void run_riscv_tests(void) {
    printf("\n=== RISC-V Architecture Tests ===\n");
    
    printf("\n--- RISC-V 32-bit Tests ---\n");
    run_riscv32_tests();
    
    printf("\n--- RISC-V 64-bit Tests ---\n");
    run_riscv64_tests();
    
    printf("RISC-V architecture tests completed.\n");
}
