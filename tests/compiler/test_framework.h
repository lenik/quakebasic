#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../include/compiler.h"
#include "../../include/parser.h"
#include "../../include/ast.h"
#include "../../include/utils.h"
#include "../../include/lexer.h"

// Test framework macros
extern int tests_run;
extern int tests_passed;

#define TEST(name) \
    void test_##name(void); \
    void run_test_##name(void) { \
        printf("Running test: %s... ", #name); \
        fflush(stdout); \
        test_##name(); \
        tests_run++; \
        tests_passed++; \
        printf("PASSED\n"); \
    } \
    void test_##name(void)

#define ASSERT(condition) \
    do { \
        if (!(condition)) { \
            printf("FAILED\n"); \
            printf("  Assertion failed: %s\n", #condition); \
            printf("  File: %s, Line: %d\n", __FILE__, __LINE__); \
            exit(1); \
        } \
    } while(0)

// Test utilities
static inline ast_node_t* parse_basic_code(const char* code) {
    lexer_t lexer;
    lexer_init(&lexer, code);
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ast_node_t* program = parser_parse_program(&parser);
    
    // Note: No shutdown functions needed for parser/lexer
    
    return program;
}

static inline bool file_exists(const char* filename) {
    struct stat st;
    return stat(filename, &st) == 0;
}

static inline char* read_file_content(const char* filename) {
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

// Test runner declarations
void run_core_tests(void);
void run_x86_tests(void);
void run_arm_tests(void);
void run_riscv_tests(void);

#endif // TEST_FRAMEWORK_H
