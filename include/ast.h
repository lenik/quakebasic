#ifndef AST_H
#define AST_H

#include "qb_types.h"
#include "lexer.h"

// AST node types
typedef enum {
    AST_PROGRAM,
    AST_STATEMENT_LIST,
    AST_PRINT_STMT,
    AST_INPUT_STMT,
    AST_ASSIGNMENT,
    AST_IF_STMT,
    AST_FOR_STMT,
    AST_DO_STMT,
    AST_WHILE_STMT,
    AST_SUB_STMT,
    AST_FUNCTION_STMT,
    AST_CALL_STMT,
    AST_DIM_STMT,
    AST_SCREEN_STMT,
    AST_PSET_STMT,
    AST_LINE_STMT,
    AST_CIRCLE_STMT,
    AST_GOTO_STMT,
    AST_GOSUB_STMT,
    AST_RETURN_STMT,
    AST_EXIT_STMT,
    AST_END_STMT,
    AST_REM_STMT,
    
    // Expressions
    AST_BINARY_EXPR,
    AST_UNARY_EXPR,
    AST_LITERAL_EXPR,
    AST_IDENTIFIER_EXPR,
    AST_CALL_EXPR,
    AST_ARRAY_ACCESS,
    
    // Types
    AST_TYPE_SPEC,
    AST_PARAMETER_LIST,
    AST_ARGUMENT_LIST,
    AST_VARIABLE_DECL
} ast_node_type_t;

// Forward declaration
struct ast_node;

// AST node structure
typedef struct ast_node {
    ast_node_type_t type;
    int line;
    int column;
    
    union {
        // Statements
        struct {
            struct ast_node *expressions;
            int expr_count;
        } print_stmt;
        
        struct {
            struct ast_node *variable;
            struct ast_node *prompt;
        } input_stmt;
        
        struct {
            struct ast_node *variable;
            struct ast_node *expression;
        } assignment;
        
        struct {
            struct ast_node *condition;
            struct ast_node *then_stmt;
            struct ast_node *else_stmt;
        } if_stmt;
        
        struct {
            struct ast_node *variable;
            struct ast_node *start;
            struct ast_node *end;
            struct ast_node *step;
            struct ast_node *body;
        } for_stmt;
        
        struct {
            struct ast_node *body;
            struct ast_node *condition;
            bool is_while;
        } do_stmt;
        
        struct {
            struct ast_node *condition;
            struct ast_node *body;
        } while_stmt;
        
        struct {
            char *name;
            struct ast_node *parameters;
            struct ast_node *body;
            qb_type_t return_type;
        } sub_stmt;
        
        struct {
            char *name;
            struct ast_node *parameters;
            struct ast_node *body;
            qb_type_t return_type;
        } function_stmt;
        
        struct {
            char *name;
            struct ast_node *arguments;
        } call_stmt;
        
        struct {
            struct ast_node *variables;
            int var_count;
        } dim_stmt;
        
        struct {
            struct ast_node *mode;
            struct ast_node *width;
            struct ast_node *height;
            struct ast_node *colors;
        } screen_stmt;
        
        struct {
            struct ast_node *x;
            struct ast_node *y;
            struct ast_node *color;
        } pset_stmt;
        
        struct {
            struct ast_node *x1;
            struct ast_node *y1;
            struct ast_node *x2;
            struct ast_node *y2;
            struct ast_node *color;
        } line_stmt;
        
        struct {
            struct ast_node *x;
            struct ast_node *y;
            struct ast_node *radius;
            struct ast_node *color;
        } circle_stmt;
        
        struct {
            struct ast_node *target;
        } goto_stmt;
        
        struct {
            struct ast_node *target;
        } gosub_stmt;
        
        struct {
            struct ast_node *value;
        } return_stmt;
        
        struct {
            char *text;
        } rem_stmt;
        
        // Expressions
        struct {
            token_type_t operator;
            struct ast_node *left;
            struct ast_node *right;
        } binary_expr;
        
        struct {
            token_type_t operator;
            struct ast_node *operand;
        } unary_expr;
        
        struct {
            qb_value_t value;
        } literal_expr;
        
        struct {
            char *name;
        } identifier_expr;
        
        struct {
            char *name;
            struct ast_node *arguments;
        } call_expr;
        
        struct {
            struct ast_node *array;
            struct ast_node *indices;
            int index_count;
        } array_access;
        
        // Type specification
        struct {
            qb_type_t type;
            struct ast_node *array_bounds;
        } type_spec;
        
        // Variable declaration
        struct {
            char *name;
            struct ast_node *type_spec;
        } variable_decl;
        
        // Lists
        struct {
            struct ast_node **items;
            int count;
            int capacity;
        } list;
    } data;
    
    struct ast_node *next;
} ast_node_t;

// AST functions
ast_node_t* ast_create_node(ast_node_type_t type, int line, int column);
void ast_free_node(ast_node_t *node);
void ast_print_tree(ast_node_t *node, int indent);

// Statement constructors
ast_node_t* ast_create_print_stmt(ast_node_t *expressions, int expr_count);
ast_node_t* ast_create_input_stmt(ast_node_t *variable, ast_node_t *prompt);
ast_node_t* ast_create_assignment(ast_node_t *variable, ast_node_t *expression);
ast_node_t* ast_create_if_stmt(ast_node_t *condition, ast_node_t *then_stmt, ast_node_t *else_stmt);
ast_node_t* ast_create_for_stmt(ast_node_t *variable, ast_node_t *start, ast_node_t *end, ast_node_t *step, ast_node_t *body);
ast_node_t* ast_create_call_stmt(const char *name, ast_node_t *arguments);
ast_node_t* ast_create_dim_stmt(ast_node_t *variables, int var_count);

// Expression constructors
ast_node_t* ast_create_binary_expr(token_type_t operator, ast_node_t *left, ast_node_t *right);
ast_node_t* ast_create_unary_expr(token_type_t operator, ast_node_t *operand);
ast_node_t* ast_create_literal_expr(qb_value_t value);
ast_node_t* ast_create_identifier_expr(const char *name);
ast_node_t* ast_create_call_expr(const char *name, ast_node_t *arguments);

// List functions
ast_node_t* ast_create_list(void);
void ast_list_add(ast_node_t *list, ast_node_t *item);

#endif // AST_H
