#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "lexer.h"

// Test framework
static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    static void test_##name(void); \
    static void run_test_##name(void) { \
        printf("Running test: %s... ", #name); \
        fflush(stdout); \
        test_##name(); \
        tests_passed++; \
        printf("PASSED\n"); \
    } \
    static void test_##name(void)

#define ASSERT(condition) \
    do { \
        tests_run++; \
        if (!(condition)) { \
            printf("FAILED\n  Assertion failed: %s\n  File: %s, Line: %d\n", \
                   #condition, __FILE__, __LINE__); \
            exit(1); \
        } \
    } while(0)

#define ASSERT_TOKEN(lexer, expected_type, expected_text) \
    do { \
        token_t token = lexer_next_token(lexer); \
        ASSERT(token.type == expected_type); \
        if (expected_text) { \
            ASSERT(token.text != NULL); \
            ASSERT(strcmp(token.text, expected_text) == 0); \
        } \
        token_free(&token); \
    } while(0)

// Lexer Tests

TEST(lexer_init) {
    lexer_t lexer;
    const char* source = "PRINT \"Hello\"";
    
    lexer_init(&lexer, source);
    ASSERT(lexer.source == source);
    ASSERT(lexer.current == source);
    ASSERT(lexer.line == 1);
    ASSERT(lexer.column == 1);
}

TEST(lexer_keywords) {
    lexer_t lexer;
    const char* source = "PRINT INPUT IF THEN ELSE FOR NEXT DO LOOP WHILE";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "PRINT");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "INPUT");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "IF");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "THEN");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "ELSE");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "FOR");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "NEXT");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "DO");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "LOOP");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "WHILE");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_identifiers) {
    lexer_t lexer;
    const char* source = "x variable_name test123 _underscore";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_IDENTIFIER, "x");
    ASSERT_TOKEN(&lexer, TOKEN_IDENTIFIER, "variable_name");
    ASSERT_TOKEN(&lexer, TOKEN_IDENTIFIER, "test123");
    ASSERT_TOKEN(&lexer, TOKEN_IDENTIFIER, "_underscore");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_numbers) {
    lexer_t lexer;
    const char* source = "42 3.14 123% 456& 789! 1.5#";
    
    lexer_init(&lexer, source);
    
    token_t token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_INTEGER);
    ASSERT(token.value.integer == 42);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_SINGLE);
    ASSERT(token.value.single == 3.14f);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_INTEGER);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_LONG);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_SINGLE);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_DOUBLE);
    token_free(&token);
    
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_strings) {
    lexer_t lexer;
    const char* source = "\"Hello World\" \"Test\" \"\"";
    
    lexer_init(&lexer, source);
    
    token_t token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_STRING);
    ASSERT(strcmp(token.value.string, "Hello World") == 0);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_STRING);
    ASSERT(strcmp(token.value.string, "Test") == 0);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_STRING);
    ASSERT(strcmp(token.value.string, "") == 0);
    token_free(&token);
    
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_operators) {
    lexer_t lexer;
    const char* source = "+ - * / ^ = < > <= >= <>";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_PLUS, "+");
    ASSERT_TOKEN(&lexer, TOKEN_MINUS, "-");
    ASSERT_TOKEN(&lexer, TOKEN_MULTIPLY, "*");
    ASSERT_TOKEN(&lexer, TOKEN_DIVIDE, "/");
    ASSERT_TOKEN(&lexer, TOKEN_POWER, "^");
    ASSERT_TOKEN(&lexer, TOKEN_EQUAL, "=");
    ASSERT_TOKEN(&lexer, TOKEN_LESS, "<");
    ASSERT_TOKEN(&lexer, TOKEN_GREATER, ">");
    ASSERT_TOKEN(&lexer, TOKEN_LESS_EQUAL, "<=");
    ASSERT_TOKEN(&lexer, TOKEN_GREATER_EQUAL, ">=");
    ASSERT_TOKEN(&lexer, TOKEN_NOT_EQUAL, "<>");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_delimiters) {
    lexer_t lexer;
    const char* source = "( ) , ; : .";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_LPAREN, "(");
    ASSERT_TOKEN(&lexer, TOKEN_RPAREN, ")");
    ASSERT_TOKEN(&lexer, TOKEN_COMMA, ",");
    ASSERT_TOKEN(&lexer, TOKEN_SEMICOLON, ";");
    ASSERT_TOKEN(&lexer, TOKEN_COLON, ":");
    ASSERT_TOKEN(&lexer, TOKEN_DOT, ".");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_comments) {
    lexer_t lexer;
    const char* source = "' This is a comment\nPRINT \"Hello\"";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_COMMENT, "' This is a comment");
    ASSERT_TOKEN(&lexer, TOKEN_NEWLINE, "\n");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "PRINT");
    ASSERT_TOKEN(&lexer, TOKEN_STRING, "\"Hello\"");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_newlines) {
    lexer_t lexer;
    const char* source = "PRINT\n\"Hello\"\n\nEND";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "PRINT");
    ASSERT_TOKEN(&lexer, TOKEN_NEWLINE, "\n");
    ASSERT_TOKEN(&lexer, TOKEN_STRING, "\"Hello\"");
    ASSERT_TOKEN(&lexer, TOKEN_NEWLINE, "\n");
    ASSERT_TOKEN(&lexer, TOKEN_NEWLINE, "\n");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "END");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

TEST(lexer_line_numbers) {
    lexer_t lexer;
    const char* source = "PRINT \"Line 1\"\nPRINT \"Line 2\"";
    
    lexer_init(&lexer, source);
    
    token_t token = lexer_next_token(&lexer);
    ASSERT(token.line == 1);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.line == 1);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.line == 1);
    token_free(&token);
    
    token = lexer_next_token(&lexer);
    ASSERT(token.line == 2);
    token_free(&token);
}

TEST(lexer_error_handling) {
    lexer_t lexer;
    const char* source = "\"Unterminated string";
    
    lexer_init(&lexer, source);
    
    token_t token = lexer_next_token(&lexer);
    ASSERT(token.type == TOKEN_ERROR);
    token_free(&token);
}

TEST(lexer_case_insensitive_keywords) {
    lexer_t lexer;
    const char* source = "print Print PRINT pRiNt";
    
    lexer_init(&lexer, source);
    
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "print");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "Print");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "PRINT");
    ASSERT_TOKEN(&lexer, TOKEN_KEYWORD, "pRiNt");
    ASSERT_TOKEN(&lexer, TOKEN_EOF, NULL);
}

// Test runner
int main(void) {
    printf("QuakeBasic Lexer Tests\n");
    printf("======================\n\n");
    
    run_test_lexer_init();
    run_test_lexer_keywords();
    run_test_lexer_identifiers();
    run_test_lexer_numbers();
    run_test_lexer_strings();
    run_test_lexer_operators();
    run_test_lexer_delimiters();
    run_test_lexer_comments();
    run_test_lexer_newlines();
    run_test_lexer_line_numbers();
    run_test_lexer_error_handling();
    run_test_lexer_case_insensitive_keywords();
    
    printf("\n======================\n");
    printf("Tests run: %d\n", tests_run);
    printf("Tests passed: %d\n", tests_passed);
    printf("All lexer tests PASSED!\n");
    
    return 0;
}
