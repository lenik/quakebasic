#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "qb_types.h"
#include "ast.h"
#include "hal.h"

// Variable storage
typedef struct variable_table {
    qb_variable_t *variables;
    struct variable_table *parent;
} variable_table_t;

// Interpreter state
typedef struct {
    variable_table_t *globals;
    variable_table_t *current_scope;
    bool running;
    qb_error_t last_error;
    char *error_message;
    int screen_mode;
} interpreter_t;

// Interpreter functions
qb_error_t interpreter_init(interpreter_t *interp);
void interpreter_shutdown(interpreter_t *interp);
qb_error_t interpreter_execute(interpreter_t *interp, ast_node_t *program);
qb_error_t interpreter_execute_statement(interpreter_t *interp, ast_node_t *stmt);
qb_value_t interpreter_evaluate_expression(interpreter_t *interp, ast_node_t *expr);

// Variable management
qb_variable_t* interpreter_get_variable(interpreter_t *interp, const char *name);
qb_error_t interpreter_set_variable(interpreter_t *interp, const char *name, qb_value_t value);
variable_table_t* variable_table_create(variable_table_t *parent);
void variable_table_destroy(variable_table_t *table);

// Value operations
qb_value_t qb_value_create_integer(int value);
qb_value_t qb_value_create_string(const char *value);
void qb_value_free(qb_value_t *value);
qb_value_t qb_value_copy(qb_value_t value);
bool qb_value_is_true(qb_value_t value);
qb_value_t qb_value_add(qb_value_t left, qb_value_t right);
qb_value_t qb_value_subtract(qb_value_t left, qb_value_t right);
qb_value_t qb_value_multiply(qb_value_t left, qb_value_t right);
qb_value_t qb_value_divide(qb_value_t left, qb_value_t right);
qb_value_t qb_value_equal(qb_value_t left, qb_value_t right);
qb_value_t qb_value_less(qb_value_t left, qb_value_t right);

#endif // INTERPRETER_H
