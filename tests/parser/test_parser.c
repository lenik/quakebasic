#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "parser.h"
#include "lexer.h"
#include "ast.h"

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

// Helper functions
static ast_node_t* parse_code(const char* code) {
    lexer_t lexer;
    lexer_init(&lexer, code);
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ast_node_t* program = parser_parse_program(&parser);
    ASSERT(!parser.had_error);
    ASSERT(program != NULL);
    
    return program;
}

static ast_node_t* parse_expression(const char* code) {
    lexer_t lexer;
    lexer_init(&lexer, code);
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ast_node_t* expr = parser_parse_expression(&parser);
    ASSERT(!parser.had_error);
    ASSERT(expr != NULL);
    
    return expr;
}

// Parser Tests

TEST(parser_init) {
    lexer_t lexer;
    lexer_init(&lexer, "PRINT \"Hello\"");
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ASSERT(parser.lexer == &lexer);
    ASSERT(!parser.had_error);
    ASSERT(!parser.panic_mode);
}

TEST(parser_simple_print) {
    ast_node_t* program = parse_code("PRINT \"Hello World\"");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 1);
    
    ast_node_t* stmt = program->data.list.items[0];
    ASSERT(stmt->type == AST_PRINT_STMT);
    ASSERT(stmt->data.print_stmt.expressions != NULL);
    ASSERT(stmt->data.print_stmt.expressions->type == AST_STATEMENT_LIST);
    ASSERT(stmt->data.print_stmt.expressions->data.list.count == 1);
    
    ast_node_t* expr = stmt->data.print_stmt.expressions->data.list.items[0];
    ASSERT(expr->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.literal_expr.value.type == QB_TYPE_STRING);
    ASSERT(strcmp(expr->data.literal_expr.value.data.string, "Hello World") == 0);
    
    ast_free_node(program);
}

TEST(parser_multiple_print_expressions) {
    ast_node_t* program = parse_code("PRINT \"Hello\"; 42; \"World\"");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 1);
    
    ast_node_t* stmt = program->data.list.items[0];
    ASSERT(stmt->type == AST_PRINT_STMT);
    ASSERT(stmt->data.print_stmt.expressions->data.list.count == 3);
    
    // Check first expression (string)
    ast_node_t* expr1 = stmt->data.print_stmt.expressions->data.list.items[0];
    ASSERT(expr1->type == AST_LITERAL_EXPR);
    ASSERT(expr1->data.literal_expr.value.type == QB_TYPE_STRING);
    
    // Check second expression (integer)
    ast_node_t* expr2 = stmt->data.print_stmt.expressions->data.list.items[1];
    ASSERT(expr2->type == AST_LITERAL_EXPR);
    ASSERT(expr2->data.literal_expr.value.type == QB_TYPE_INTEGER);
    ASSERT(expr2->data.literal_expr.value.data.integer == 42);
    
    // Check third expression (string)
    ast_node_t* expr3 = stmt->data.print_stmt.expressions->data.list.items[2];
    ASSERT(expr3->type == AST_LITERAL_EXPR);
    ASSERT(expr3->data.literal_expr.value.type == QB_TYPE_STRING);
    
    ast_free_node(program);
}

TEST(parser_assignment) {
    ast_node_t* program = parse_code("x = 42");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 1);
    
    ast_node_t* stmt = program->data.list.items[0];
    ASSERT(stmt->type == AST_ASSIGNMENT);
    
    // Check variable
    ASSERT(stmt->data.assignment.variable->type == AST_IDENTIFIER_EXPR);
    ASSERT(strcmp(stmt->data.assignment.variable->data.identifier_expr.name, "x") == 0);
    
    // Check expression
    ASSERT(stmt->data.assignment.expression->type == AST_LITERAL_EXPR);
    ASSERT(stmt->data.assignment.expression->data.literal_expr.value.type == QB_TYPE_INTEGER);
    ASSERT(stmt->data.assignment.expression->data.literal_expr.value.data.integer == 42);
    
    ast_free_node(program);
}

TEST(parser_arithmetic_expressions) {
    ast_node_t* expr = parse_expression("10 + 20 * 3");
    
    ASSERT(expr->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.operator == TOKEN_PLUS);
    
    // Left operand should be 10
    ASSERT(expr->data.binary_expr.left->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.binary_expr.left->data.literal_expr.value.data.integer == 10);
    
    // Right operand should be (20 * 3)
    ASSERT(expr->data.binary_expr.right->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.right->data.binary_expr.operator == TOKEN_MULTIPLY);
    
    ast_free_node(expr);
}

TEST(parser_parenthesized_expressions) {
    ast_node_t* expr = parse_expression("(10 + 20) * 3");
    
    ASSERT(expr->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.operator == TOKEN_MULTIPLY);
    
    // Left operand should be (10 + 20)
    ASSERT(expr->data.binary_expr.left->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.left->data.binary_expr.operator == TOKEN_PLUS);
    
    // Right operand should be 3
    ASSERT(expr->data.binary_expr.right->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.binary_expr.right->data.literal_expr.value.data.integer == 3);
    
    ast_free_node(expr);
}

TEST(parser_unary_expressions) {
    ast_node_t* expr = parse_expression("-42");
    
    ASSERT(expr->type == AST_UNARY_EXPR);
    ASSERT(expr->data.unary_expr.operator == TOKEN_MINUS);
    ASSERT(expr->data.unary_expr.operand->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.unary_expr.operand->data.literal_expr.value.data.integer == 42);
    
    ast_free_node(expr);
}

TEST(parser_identifier_expressions) {
    ast_node_t* expr = parse_expression("variable_name");
    
    ASSERT(expr->type == AST_IDENTIFIER_EXPR);
    ASSERT(strcmp(expr->data.identifier_expr.name, "variable_name") == 0);
    
    ast_free_node(expr);
}

TEST(parser_function_calls) {
    ast_node_t* expr = parse_expression("SIN(3.14159)");
    
    ASSERT(expr->type == AST_CALL_EXPR);
    ASSERT(strcmp(expr->data.call_expr.name, "SIN") == 0);
    ASSERT(expr->data.call_expr.arguments != NULL);
    ASSERT(expr->data.call_expr.arguments->type == AST_STATEMENT_LIST);
    ASSERT(expr->data.call_expr.arguments->data.list.count == 1);
    
    ast_node_t* arg = expr->data.call_expr.arguments->data.list.items[0];
    ASSERT(arg->type == AST_LITERAL_EXPR);
    ASSERT(arg->data.literal_expr.value.type == QB_TYPE_SINGLE);
    
    ast_free_node(expr);
}

TEST(parser_multiple_statements) {
    ast_node_t* program = parse_code("x = 10\ny = 20\nPRINT x + y");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 3);
    
    // First statement: x = 10
    ast_node_t* stmt1 = program->data.list.items[0];
    ASSERT(stmt1->type == AST_ASSIGNMENT);
    
    // Second statement: y = 20
    ast_node_t* stmt2 = program->data.list.items[1];
    ASSERT(stmt2->type == AST_ASSIGNMENT);
    
    // Third statement: PRINT x + y
    ast_node_t* stmt3 = program->data.list.items[2];
    ASSERT(stmt3->type == AST_PRINT_STMT);
    
    ast_free_node(program);
}

TEST(parser_operator_precedence) {
    // Test that multiplication has higher precedence than addition
    ast_node_t* expr = parse_expression("2 + 3 * 4");
    
    ASSERT(expr->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.operator == TOKEN_PLUS);
    
    // Left should be 2
    ASSERT(expr->data.binary_expr.left->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.binary_expr.left->data.literal_expr.value.data.integer == 2);
    
    // Right should be (3 * 4)
    ASSERT(expr->data.binary_expr.right->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.right->data.binary_expr.operator == TOKEN_MULTIPLY);
    
    ast_free_node(expr);
}

TEST(parser_power_right_associative) {
    // Test that power operator is right associative: 2^3^2 = 2^(3^2)
    ast_node_t* expr = parse_expression("2 ^ 3 ^ 2");
    
    ASSERT(expr->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.operator == TOKEN_POWER);
    
    // Left should be 2
    ASSERT(expr->data.binary_expr.left->type == AST_LITERAL_EXPR);
    ASSERT(expr->data.binary_expr.left->data.literal_expr.value.data.integer == 2);
    
    // Right should be (3 ^ 2)
    ASSERT(expr->data.binary_expr.right->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.right->data.binary_expr.operator == TOKEN_POWER);
    
    ast_free_node(expr);
}

TEST(parser_comparison_operators) {
    ast_node_t* expr = parse_expression("x < y");
    
    ASSERT(expr->type == AST_BINARY_EXPR);
    ASSERT(expr->data.binary_expr.operator == TOKEN_LESS);
    
    ASSERT(expr->data.binary_expr.left->type == AST_IDENTIFIER_EXPR);
    ASSERT(expr->data.binary_expr.right->type == AST_IDENTIFIER_EXPR);
    
    ast_free_node(expr);
}

TEST(parser_error_recovery) {
    lexer_t lexer;
    lexer_init(&lexer, "PRINT\n PRINT \"Hello\"");
    
    parser_t parser;
    parser_init(&parser, &lexer);
    
    ast_node_t* program = parser_parse_program(&parser);
    
    // Parser should recover from the first incomplete PRINT and parse the second one
    ASSERT(program != NULL);
    ASSERT(program->type == AST_STATEMENT_LIST);
    
    ast_free_node(program);
}

TEST(parser_empty_program) {
    ast_node_t* program = parse_code("");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 0);
    
    ast_free_node(program);
}

TEST(parser_comments_ignored) {
    ast_node_t* program = parse_code("' This is a comment\nPRINT \"Hello\"");
    
    ASSERT(program->type == AST_STATEMENT_LIST);
    ASSERT(program->data.list.count == 1);
    
    ast_node_t* stmt = program->data.list.items[0];
    ASSERT(stmt->type == AST_PRINT_STMT);
    
    ast_free_node(program);
}

// Test runner
int main(void) {
    printf("QuakeBasic Parser Tests\n");
    printf("=======================\n\n");
    
    run_test_parser_init();
    run_test_parser_simple_print();
    run_test_parser_multiple_print_expressions();
    run_test_parser_assignment();
    run_test_parser_arithmetic_expressions();
    run_test_parser_parenthesized_expressions();
    run_test_parser_unary_expressions();
    run_test_parser_identifier_expressions();
    run_test_parser_function_calls();
    run_test_parser_multiple_statements();
    run_test_parser_operator_precedence();
    run_test_parser_power_right_associative();
    run_test_parser_comparison_operators();
    run_test_parser_error_recovery();
    run_test_parser_empty_program();
    run_test_parser_comments_ignored();
    
    printf("\n=======================\n");
    printf("Tests run: %d\n", tests_run);
    printf("Tests passed: %d\n", tests_passed);
    printf("All parser tests PASSED!\n");
    
    return 0;
}
