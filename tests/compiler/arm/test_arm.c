#include "../test_framework.h"

// ARM architecture test runner - includes all ARM variant tests
extern void run_arm32_tests(void);
extern void run_arm_thumb_tests(void);
extern void run_arm64_tests(void);

void run_arm_tests(void) {
    printf("\n=== ARM Architecture Tests ===\n");
    
    printf("\n--- ARM 32-bit Tests ---\n");
    run_arm32_tests();
    
    printf("\n--- ARM Thumb Mode Tests ---\n");
    run_arm_thumb_tests();
    
    printf("\n--- ARM 64-bit (AArch64) Tests ---\n");
    run_arm64_tests();
    
    printf("ARM architecture tests completed.\n");
}
