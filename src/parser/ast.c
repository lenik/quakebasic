#include "ast.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ast_node_t* ast_create_node(ast_node_type_t type, int line, int column) {
    ast_node_t *node = calloc(1, sizeof(ast_node_t));
    if (!node) return NULL;
    
    node->type = type;
    node->line = line;
    node->column = column;
    node->next = NULL;
    
    return node;
}

void ast_free_node(ast_node_t *node) {
    if (!node) return;
    
    switch (node->type) {
        case AST_PRINT_STMT:
            ast_free_node(node->data.print_stmt.expressions);
            break;
            
        case AST_INPUT_STMT:
            ast_free_node(node->data.input_stmt.variable);
            ast_free_node(node->data.input_stmt.prompt);
            break;
            
        case AST_ASSIGNMENT:
            ast_free_node(node->data.assignment.variable);
            ast_free_node(node->data.assignment.expression);
            break;
            
        case AST_IF_STMT:
            ast_free_node(node->data.if_stmt.condition);
            ast_free_node(node->data.if_stmt.then_stmt);
            ast_free_node(node->data.if_stmt.else_stmt);
            break;
            
        case AST_FOR_STMT:
            ast_free_node(node->data.for_stmt.variable);
            ast_free_node(node->data.for_stmt.start);
            ast_free_node(node->data.for_stmt.end);
            ast_free_node(node->data.for_stmt.step);
            ast_free_node(node->data.for_stmt.body);
            break;
            
        case AST_BINARY_EXPR:
            ast_free_node(node->data.binary_expr.left);
            ast_free_node(node->data.binary_expr.right);
            break;
            
        case AST_UNARY_EXPR:
            ast_free_node(node->data.unary_expr.operand);
            break;
            
        case AST_LITERAL_EXPR:
            if (node->data.literal_expr.value.type == QB_TYPE_STRING && 
                node->data.literal_expr.value.data.string) {
                free(node->data.literal_expr.value.data.string);
            }
            break;
            
        case AST_IDENTIFIER_EXPR:
            if (node->data.identifier_expr.name) {
                free(node->data.identifier_expr.name);
            }
            break;
            
        case AST_CALL_EXPR:
            if (node->data.call_expr.name) {
                free(node->data.call_expr.name);
            }
            ast_free_node(node->data.call_expr.arguments);
            break;
            
        case AST_STATEMENT_LIST:
            if (node->data.list.items) {
                for (int i = 0; i < node->data.list.count; i++) {
                    ast_free_node(node->data.list.items[i]);
                }
                free(node->data.list.items);
            }
            break;
            
        default:
            break;
    }
    
    free(node);
}

ast_node_t* ast_create_print_stmt(ast_node_t *expressions, int expr_count) {
    ast_node_t *node = ast_create_node(AST_PRINT_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.print_stmt.expressions = expressions;
    node->data.print_stmt.expr_count = expr_count;
    
    return node;
}

ast_node_t* ast_create_input_stmt(ast_node_t *variable, ast_node_t *prompt) {
    ast_node_t *node = ast_create_node(AST_INPUT_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.input_stmt.variable = variable;
    node->data.input_stmt.prompt = prompt;
    
    return node;
}

ast_node_t* ast_create_assignment(ast_node_t *variable, ast_node_t *expression) {
    ast_node_t *node = ast_create_node(AST_ASSIGNMENT, 0, 0);
    if (!node) return NULL;
    
    node->data.assignment.variable = variable;
    node->data.assignment.expression = expression;
    
    return node;
}

ast_node_t* ast_create_if_stmt(ast_node_t *condition, ast_node_t *then_stmt, ast_node_t *else_stmt) {
    ast_node_t *node = ast_create_node(AST_IF_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.if_stmt.condition = condition;
    node->data.if_stmt.then_stmt = then_stmt;
    node->data.if_stmt.else_stmt = else_stmt;
    
    return node;
}

ast_node_t* ast_create_for_stmt(ast_node_t *variable, ast_node_t *start, ast_node_t *end, ast_node_t *step, ast_node_t *body) {
    ast_node_t *node = ast_create_node(AST_FOR_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.for_stmt.variable = variable;
    node->data.for_stmt.start = start;
    node->data.for_stmt.end = end;
    node->data.for_stmt.step = step;
    node->data.for_stmt.body = body;
    
    return node;
}

ast_node_t* ast_create_call_stmt(const char *name, ast_node_t *arguments) {
    ast_node_t *node = ast_create_node(AST_CALL_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.call_stmt.name = qb_strdup(name);
    node->data.call_stmt.arguments = arguments;
    
    return node;
}

ast_node_t* ast_create_dim_stmt(ast_node_t *variables, int var_count) {
    ast_node_t *node = ast_create_node(AST_DIM_STMT, 0, 0);
    if (!node) return NULL;
    
    node->data.dim_stmt.variables = variables;
    node->data.dim_stmt.var_count = var_count;
    
    return node;
}

ast_node_t* ast_create_binary_expr(token_type_t operator, ast_node_t *left, ast_node_t *right) {
    ast_node_t *node = ast_create_node(AST_BINARY_EXPR, 0, 0);
    if (!node) return NULL;
    
    node->data.binary_expr.operator = operator;
    node->data.binary_expr.left = left;
    node->data.binary_expr.right = right;
    
    return node;
}

ast_node_t* ast_create_unary_expr(token_type_t operator, ast_node_t *operand) {
    ast_node_t *node = ast_create_node(AST_UNARY_EXPR, 0, 0);
    if (!node) return NULL;
    
    node->data.unary_expr.operator = operator;
    node->data.unary_expr.operand = operand;
    
    return node;
}

ast_node_t* ast_create_literal_expr(qb_value_t value) {
    ast_node_t *node = ast_create_node(AST_LITERAL_EXPR, 0, 0);
    if (!node) return NULL;
    
    node->data.literal_expr.value = value;
    
    return node;
}

ast_node_t* ast_create_identifier_expr(const char *name) {
    ast_node_t *node = ast_create_node(AST_IDENTIFIER_EXPR, 0, 0);
    if (!node) return NULL;
    
    node->data.identifier_expr.name = qb_strdup(name);
    
    return node;
}

ast_node_t* ast_create_call_expr(const char *name, ast_node_t *arguments) {
    ast_node_t *node = ast_create_node(AST_CALL_EXPR, 0, 0);
    if (!node) return NULL;
    
    node->data.call_expr.name = qb_strdup(name);
    node->data.call_expr.arguments = arguments;
    
    return node;
}

ast_node_t* ast_create_list(void) {
    ast_node_t *node = ast_create_node(AST_STATEMENT_LIST, 0, 0);
    if (!node) return NULL;
    
    node->data.list.items = NULL;
    node->data.list.count = 0;
    node->data.list.capacity = 0;
    
    return node;
}

void ast_list_add(ast_node_t *list, ast_node_t *item) {
    if (!list || list->type != AST_STATEMENT_LIST || !item) return;
    
    if (list->data.list.count >= list->data.list.capacity) {
        int new_capacity = list->data.list.capacity == 0 ? 8 : list->data.list.capacity * 2;
        ast_node_t **new_items = realloc(list->data.list.items, new_capacity * sizeof(ast_node_t*));
        if (!new_items) return;
        
        list->data.list.items = new_items;
        list->data.list.capacity = new_capacity;
    }
    
    list->data.list.items[list->data.list.count++] = item;
}

void ast_print_tree(ast_node_t *node, int indent) {
    if (!node) return;
    
    for (int i = 0; i < indent; i++) printf("  ");
    
    switch (node->type) {
        case AST_PROGRAM:
            printf("PROGRAM\n");
            break;
        case AST_PRINT_STMT:
            printf("PRINT\n");
            for (int i = 0; i < node->data.print_stmt.expr_count; i++) {
                ast_print_tree(&node->data.print_stmt.expressions[i], indent + 1);
            }
            break;
        case AST_ASSIGNMENT:
            printf("ASSIGNMENT\n");
            ast_print_tree(node->data.assignment.variable, indent + 1);
            ast_print_tree(node->data.assignment.expression, indent + 1);
            break;
        case AST_BINARY_EXPR:
            printf("BINARY_EXPR (%s)\n", token_type_name(node->data.binary_expr.operator));
            ast_print_tree(node->data.binary_expr.left, indent + 1);
            ast_print_tree(node->data.binary_expr.right, indent + 1);
            break;
        case AST_LITERAL_EXPR:
            printf("LITERAL: ");
            switch (node->data.literal_expr.value.type) {
                case QB_TYPE_INTEGER:
                    printf("%d\n", node->data.literal_expr.value.data.integer);
                    break;
                case QB_TYPE_STRING:
                    printf("\"%s\"\n", node->data.literal_expr.value.data.string);
                    break;
                default:
                    printf("(unknown type)\n");
                    break;
            }
            break;
        case AST_IDENTIFIER_EXPR:
            printf("IDENTIFIER: %s\n", node->data.identifier_expr.name);
            break;
        case AST_STATEMENT_LIST:
            printf("STATEMENT_LIST\n");
            for (int i = 0; i < node->data.list.count; i++) {
                ast_print_tree(node->data.list.items[i], indent + 1);
            }
            break;
        default:
            printf("(unknown node type)\n");
            break;
    }
}
