#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast.h"

// Parser state
typedef struct {
    lexer_t *lexer;
    token_t current_token;
    token_t previous_token;
    bool had_error;
    bool panic_mode;
} parser_t;

// Parser functions
void parser_init(parser_t *parser, lexer_t *lexer);
ast_node_t* parser_parse_program(parser_t *parser);
void parser_error(parser_t *parser, const char *message);
void parser_error_at_current(parser_t *parser, const char *message);
void parser_error_at_previous(parser_t *parser, const char *message);

// Internal parser functions
void parser_advance(parser_t *parser);
bool parser_check(parser_t *parser, token_type_t type);
bool parser_match(parser_t *parser, token_type_t type);
void parser_consume(parser_t *parser, token_type_t type, const char *message);
void parser_synchronize(parser_t *parser);

// Statement parsing
ast_node_t* parser_parse_statement(parser_t *parser);
ast_node_t* parser_parse_print_statement(parser_t *parser);
ast_node_t* parser_parse_input_statement(parser_t *parser);
ast_node_t* parser_parse_assignment(parser_t *parser);
ast_node_t* parser_parse_if_statement(parser_t *parser);
ast_node_t* parser_parse_for_statement(parser_t *parser);
ast_node_t* parser_parse_do_statement(parser_t *parser);
ast_node_t* parser_parse_while_statement(parser_t *parser);
ast_node_t* parser_parse_dim_statement(parser_t *parser);
ast_node_t* parser_parse_screen_statement(parser_t *parser);
ast_node_t* parser_parse_pset_statement(parser_t *parser);
ast_node_t* parser_parse_line_statement(parser_t *parser);
ast_node_t* parser_parse_circle_statement(parser_t *parser);
ast_node_t* parser_parse_call_statement(parser_t *parser);
ast_node_t* parser_parse_goto_statement(parser_t *parser);
ast_node_t* parser_parse_gosub_statement(parser_t *parser);
ast_node_t* parser_parse_return_statement(parser_t *parser);
ast_node_t* parser_parse_exit_statement(parser_t *parser);
ast_node_t* parser_parse_end_statement(parser_t *parser);
ast_node_t* parser_parse_rem_statement(parser_t *parser);

// Expression parsing (precedence climbing)
ast_node_t* parser_parse_expression(parser_t *parser);
ast_node_t* parser_parse_or_expression(parser_t *parser);
ast_node_t* parser_parse_and_expression(parser_t *parser);
ast_node_t* parser_parse_equality_expression(parser_t *parser);
ast_node_t* parser_parse_comparison_expression(parser_t *parser);
ast_node_t* parser_parse_addition_expression(parser_t *parser);
ast_node_t* parser_parse_multiplication_expression(parser_t *parser);
ast_node_t* parser_parse_power_expression(parser_t *parser);
ast_node_t* parser_parse_unary_expression(parser_t *parser);
ast_node_t* parser_parse_primary_expression(parser_t *parser);

// Utility functions
ast_node_t* parser_parse_argument_list(parser_t *parser);
qb_type_t parser_parse_type_specifier(parser_t *parser);

#endif // PARSER_H
