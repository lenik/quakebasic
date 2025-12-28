#include "../test_framework.h"

// x86 architecture test runner - includes all x86 mode tests
extern void run_x86_real_mode_tests(void);
extern void run_x86_protected_mode_tests(void);
extern void run_x86_long_mode_tests(void);

void run_x86_tests(void) {
    printf("\n=== x86 Architecture Tests ===\n");
    
    printf("\n--- x86 Real Mode (16-bit) Tests ---\n");
    run_x86_real_mode_tests();
    
    printf("\n--- x86 Protected Mode (32-bit) Tests ---\n");
    run_x86_protected_mode_tests();
    
    printf("\n--- x86 Long Mode (64-bit) Tests ---\n");
    run_x86_long_mode_tests();
    
    printf("x86 architecture tests completed.\n");
}
