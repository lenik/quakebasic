#include "../test_framework.h"

// Core test runner - includes all core functionality tests
extern void run_core_init_tests(void);
extern void run_core_code_buffer_tests(void);
extern void run_core_compilation_tests(void);
extern void run_core_host_detection_tests(void);

void run_core_tests(void) {
    printf("\n=== Core Compiler Tests ===\n");
    
    printf("\n--- Initialization Tests ---\n");
    run_core_init_tests();
    
    printf("\n--- Code Buffer Tests ---\n");
    run_core_code_buffer_tests();
    
    printf("\n--- Compilation Tests ---\n");
    run_core_compilation_tests();
    
    printf("\n--- Host Detection Tests ---\n");
    run_core_host_detection_tests();
    
    printf("Core tests completed.\n");
}
