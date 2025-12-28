#include "parser.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void parser_init(parser_t *parser, lexer_t *lexer) {
    parser->lexer = lexer;
    parser->had_error = false;
    parser->panic_mode = false;
    parser_advance(parser);
}

void parser_advance(parser_t *parser) {
    parser->previous_token = parser->current_token;
    
    for (;;) {
        parser->current_token = lexer_next_token(parser->lexer);
        if (parser->current_token.type != TOKEN_ERROR) break;
        
        parser_error_at_current(parser, parser->current_token.text);
    }
}

bool parser_check(parser_t *parser, token_type_t type) {
    return parser->current_token.type == type;
}

bool parser_match(parser_t *parser, token_type_t type) {
    if (!parser_check(parser, type)) return false;
    parser_advance(parser);
    return true;
}

void parser_consume(parser_t *parser, token_type_t type, const char *message) {
    if (parser->current_token.type == type) {
        parser_advance(parser);
        return;
    }
    
    parser_error_at_current(parser, message);
}

void parser_error(parser_t *parser, const char *message) {
    parser_error_at_previous(parser, message);
}

void parser_error_at_current(parser_t *parser, const char *message) {
    if (parser->panic_mode) return;
    parser->panic_mode = true;
    
    token_t *token = &parser->current_token;
    fprintf(stderr, "[line %d] Error", token->line);
    
    if (token->type == TOKEN_EOF) {
        fprintf(stderr, " at end");
    } else if (token->type == TOKEN_ERROR) {
        // Nothing
    } else {
        fprintf(stderr, " at '%s'", token->text);
    }
    
    fprintf(stderr, ": %s\n", message);
    parser->had_error = true;
}

void parser_error_at_previous(parser_t *parser, const char *message) {
    if (parser->panic_mode) return;
    parser->panic_mode = true;
    
    token_t *token = &parser->previous_token;
    fprintf(stderr, "[line %d] Error", token->line);
    
    if (token->type == TOKEN_EOF) {
        fprintf(stderr, " at end");
    } else if (token->type == TOKEN_ERROR) {
        // Nothing
    } else {
        fprintf(stderr, " at '%s'", token->text);
    }
    
    fprintf(stderr, ": %s\n", message);
    parser->had_error = true;
}

void parser_synchronize(parser_t *parser) {
    parser->panic_mode = false;
    
    while (parser->current_token.type != TOKEN_EOF) {
        if (parser->previous_token.type == TOKEN_NEWLINE) return;
        
        switch (parser->current_token.type) {
            case TOKEN_KEYWORD:
                switch (parser->current_token.keyword) {
                    case KW_IF:
                    case KW_FOR:
                    case KW_WHILE:
                    case KW_DO:
                    case KW_PRINT:
                    case KW_INPUT:
                    case KW_DIM:
                    case KW_SUB:
                    case KW_FUNCTION:
                        return;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
        
        parser_advance(parser);
    }
}

ast_node_t* parser_parse_program(parser_t *parser) {
    ast_node_t *statements = ast_create_list();
    
    while (!parser_check(parser, TOKEN_EOF)) {
        if (parser_match(parser, TOKEN_NEWLINE) || parser_match(parser, TOKEN_COMMENT)) {
            continue;
        }
        
        ast_node_t *stmt = parser_parse_statement(parser);
        if (stmt) {
            ast_list_add(statements, stmt);
        }
        
        if (parser->panic_mode) parser_synchronize(parser);
    }
    
    return statements;
}

ast_node_t* parser_parse_statement(parser_t *parser) {
    if (parser->current_token.type == TOKEN_KEYWORD) {
        switch (parser->current_token.keyword) {
            case KW_PRINT: return parser_parse_print_statement(parser);
            case KW_INPUT: return parser_parse_input_statement(parser);
            case KW_IF: return parser_parse_if_statement(parser);
            case KW_FOR: return parser_parse_for_statement(parser);
            case KW_DO: return parser_parse_do_statement(parser);
            case KW_WHILE: return parser_parse_while_statement(parser);
            case KW_DIM: return parser_parse_dim_statement(parser);
            case KW_SCREEN: return parser_parse_screen_statement(parser);
            case KW_PSET: return parser_parse_pset_statement(parser);
            case KW_LINE: return parser_parse_line_statement(parser);
            case KW_CIRCLE: return parser_parse_circle_statement(parser);
            case KW_GOTO: return parser_parse_goto_statement(parser);
            case KW_GOSUB: return parser_parse_gosub_statement(parser);
            case KW_RETURN: return parser_parse_return_statement(parser);
            case KW_EXIT: return parser_parse_exit_statement(parser);
            case KW_END: return parser_parse_end_statement(parser);
            case KW_REM: return parser_parse_rem_statement(parser);
            default:
                break;
        }
    }
    
    // Try assignment or call statement
    if (parser->current_token.type == TOKEN_IDENTIFIER) {
        // Look ahead to see if it's assignment or call
        lexer_t temp_lexer = *parser->lexer;
        token_t temp_token = lexer_next_token(&temp_lexer);
        
        if (temp_token.type == TOKEN_EQUAL) {
            return parser_parse_assignment(parser);
        } else {
            return parser_parse_call_statement(parser);
        }
    }
    
    parser_error(parser, "Expected statement");
    return NULL;
}

ast_node_t* parser_parse_print_statement(parser_t *parser) {
    parser_advance(parser); // consume PRINT
    
    ast_node_t *expressions = ast_create_list();
    
    if (!parser_check(parser, TOKEN_NEWLINE) && !parser_check(parser, TOKEN_EOF)) {
        do {
            ast_node_t *expr = parser_parse_expression(parser);
            if (expr) {
                ast_list_add(expressions, expr);
            }
        } while (parser_match(parser, TOKEN_SEMICOLON) || parser_match(parser, TOKEN_COMMA));
    }
    
    return ast_create_print_stmt(expressions, expressions->data.list.count);
}

ast_node_t* parser_parse_assignment(parser_t *parser) {
    ast_node_t *variable = parser_parse_primary_expression(parser);
    parser_consume(parser, TOKEN_EQUAL, "Expected '=' in assignment");
    ast_node_t *expression = parser_parse_expression(parser);
    
    return ast_create_assignment(variable, expression);
}

ast_node_t* parser_parse_expression(parser_t *parser) {
    return parser_parse_or_expression(parser);
}

ast_node_t* parser_parse_or_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_and_expression(parser);
    
    while (parser_match(parser, TOKEN_OR)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_and_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_and_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_equality_expression(parser);
    
    while (parser_match(parser, TOKEN_AND)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_equality_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_equality_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_comparison_expression(parser);
    
    while (parser_match(parser, TOKEN_EQUAL) || parser_match(parser, TOKEN_NOT_EQUAL)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_comparison_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_comparison_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_addition_expression(parser);
    
    while (parser_match(parser, TOKEN_GREATER) || parser_match(parser, TOKEN_GREATER_EQUAL) ||
           parser_match(parser, TOKEN_LESS) || parser_match(parser, TOKEN_LESS_EQUAL)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_addition_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_addition_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_multiplication_expression(parser);
    
    while (parser_match(parser, TOKEN_PLUS) || parser_match(parser, TOKEN_MINUS)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_multiplication_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_multiplication_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_power_expression(parser);
    
    while (parser_match(parser, TOKEN_MULTIPLY) || parser_match(parser, TOKEN_DIVIDE) || 
           parser_match(parser, TOKEN_MOD)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_power_expression(parser);
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_power_expression(parser_t *parser) {
    ast_node_t *expr = parser_parse_unary_expression(parser);
    
    if (parser_match(parser, TOKEN_POWER)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_power_expression(parser); // Right associative
        expr = ast_create_binary_expr(operator, expr, right);
    }
    
    return expr;
}

ast_node_t* parser_parse_unary_expression(parser_t *parser) {
    if (parser_match(parser, TOKEN_NOT) || parser_match(parser, TOKEN_MINUS) || 
        parser_match(parser, TOKEN_PLUS)) {
        token_type_t operator = parser->previous_token.type;
        ast_node_t *right = parser_parse_unary_expression(parser);
        return ast_create_unary_expr(operator, right);
    }
    
    return parser_parse_primary_expression(parser);
}

ast_node_t* parser_parse_primary_expression(parser_t *parser) {
    if (parser_match(parser, TOKEN_INTEGER)) {
        qb_value_t value;
        value.type = QB_TYPE_INTEGER;
        value.data.integer = parser->previous_token.value.integer;
        return ast_create_literal_expr(value);
    }
    
    if (parser_match(parser, TOKEN_SINGLE)) {
        qb_value_t value;
        value.type = QB_TYPE_SINGLE;
        value.data.single = parser->previous_token.value.single;
        return ast_create_literal_expr(value);
    }
    
    if (parser_match(parser, TOKEN_STRING)) {
        qb_value_t value;
        value.type = QB_TYPE_STRING;
        value.data.string = qb_strdup(parser->previous_token.value.string);
        return ast_create_literal_expr(value);
    }
    
    if (parser_match(parser, TOKEN_IDENTIFIER)) {
        char *name = qb_strdup(parser->previous_token.text);
        
        if (parser_match(parser, TOKEN_LPAREN)) {
            // Function call
            ast_node_t *args = parser_parse_argument_list(parser);
            parser_consume(parser, TOKEN_RPAREN, "Expected ')' after arguments");
            return ast_create_call_expr(name, args);
        }
        
        return ast_create_identifier_expr(name);
    }
    
    if (parser_match(parser, TOKEN_LPAREN)) {
        ast_node_t *expr = parser_parse_expression(parser);
        parser_consume(parser, TOKEN_RPAREN, "Expected ')' after expression");
        return expr;
    }
    
    parser_error_at_current(parser, "Expected expression");
    return NULL;
}

ast_node_t* parser_parse_argument_list(parser_t *parser) {
    ast_node_t *args = ast_create_list();
    
    if (!parser_check(parser, TOKEN_RPAREN)) {
        do {
            ast_node_t *arg = parser_parse_expression(parser);
            if (arg) {
                ast_list_add(args, arg);
            }
        } while (parser_match(parser, TOKEN_COMMA));
    }
    
    return args;
}

// Stub implementations for other statement parsers
ast_node_t* parser_parse_input_statement(parser_t *parser) {
    parser_advance(parser); // consume INPUT
    // TODO: Implement full INPUT parsing
    return NULL;
}

ast_node_t* parser_parse_if_statement(parser_t *parser) {
    parser_advance(parser); // consume IF
    // TODO: Implement full IF parsing
    return NULL;
}

ast_node_t* parser_parse_for_statement(parser_t *parser) {
    parser_advance(parser); // consume FOR
    // TODO: Implement full FOR parsing
    return NULL;
}

ast_node_t* parser_parse_do_statement(parser_t *parser) {
    parser_advance(parser); // consume DO
    // TODO: Implement full DO parsing
    return NULL;
}

ast_node_t* parser_parse_while_statement(parser_t *parser) {
    parser_advance(parser); // consume WHILE
    // TODO: Implement full WHILE parsing
    return NULL;
}

ast_node_t* parser_parse_dim_statement(parser_t *parser) {
    parser_advance(parser); // consume DIM
    // TODO: Implement full DIM parsing
    return NULL;
}

ast_node_t* parser_parse_screen_statement(parser_t *parser) {
    parser_advance(parser); // consume SCREEN
    // TODO: Implement full SCREEN parsing
    return NULL;
}

ast_node_t* parser_parse_pset_statement(parser_t *parser) {
    parser_advance(parser); // consume PSET
    // TODO: Implement full PSET parsing
    return NULL;
}

ast_node_t* parser_parse_line_statement(parser_t *parser) {
    parser_advance(parser); // consume LINE
    // TODO: Implement full LINE parsing
    return NULL;
}

ast_node_t* parser_parse_circle_statement(parser_t *parser) {
    parser_advance(parser); // consume CIRCLE
    // TODO: Implement full CIRCLE parsing
    return NULL;
}

ast_node_t* parser_parse_call_statement(parser_t *parser) {
    // TODO: Implement full CALL parsing
    return NULL;
}

ast_node_t* parser_parse_goto_statement(parser_t *parser) {
    parser_advance(parser); // consume GOTO
    // TODO: Implement full GOTO parsing
    return NULL;
}

ast_node_t* parser_parse_gosub_statement(parser_t *parser) {
    parser_advance(parser); // consume GOSUB
    // TODO: Implement full GOSUB parsing
    return NULL;
}

ast_node_t* parser_parse_return_statement(parser_t *parser) {
    parser_advance(parser); // consume RETURN
    // TODO: Implement full RETURN parsing
    return NULL;
}

ast_node_t* parser_parse_exit_statement(parser_t *parser) {
    parser_advance(parser); // consume EXIT
    // TODO: Implement full EXIT parsing
    return NULL;
}

ast_node_t* parser_parse_end_statement(parser_t *parser) {
    parser_advance(parser); // consume END
    // TODO: Implement full END parsing
    return NULL;
}

ast_node_t* parser_parse_rem_statement(parser_t *parser) {
    parser_advance(parser); // consume REM
    // TODO: Implement full REM parsing
    return NULL;
}
