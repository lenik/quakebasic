#include "interpreter.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

qb_error_t interpreter_init(interpreter_t *interp) {
    interp->globals = variable_table_create(NULL);
    if (!interp->globals) return QB_ERROR_OUT_OF_MEMORY;
    
    interp->current_scope = interp->globals;
    interp->running = true;
    interp->last_error = QB_OK;
    interp->error_message = NULL;
    interp->screen_mode = 0; // Text mode
    
    return QB_OK;
}

void interpreter_shutdown(interpreter_t *interp) {
    if (interp->globals) {
        variable_table_destroy(interp->globals);
        interp->globals = NULL;
    }
    
    if (interp->error_message) {
        free(interp->error_message);
        interp->error_message = NULL;
    }
}

qb_error_t interpreter_execute(interpreter_t *interp, ast_node_t *program) {
    if (!program || program->type != AST_STATEMENT_LIST) {
        return QB_ERROR_INVALID_ARGUMENT;
    }
    
    for (int i = 0; i < program->data.list.count && interp->running; i++) {
        qb_error_t error = interpreter_execute_statement(interp, program->data.list.items[i]);
        if (error != QB_OK) {
            interp->last_error = error;
            return error;
        }
    }
    
    return QB_OK;
}

qb_error_t interpreter_execute_statement(interpreter_t *interp, ast_node_t *stmt) {
    if (!stmt) return QB_OK;
    
    switch (stmt->type) {
        case AST_PRINT_STMT: {
            char buf[32];
            ast_node_t *expr_list = stmt->data.print_stmt.expressions;
            
            if (expr_list && expr_list->type == AST_STATEMENT_LIST) {
                for (int i = 0; i < expr_list->data.list.count; i++) {
                    qb_value_t value = interpreter_evaluate_expression(interp, expr_list->data.list.items[i]);
                    
                    switch (value.type) {
                        case QB_TYPE_INTEGER:
                            console_write(" ");
                            sprintf(buf, "%d", value.data.integer);
                            console_write(buf);
                            console_write(" ");
                            break;
                        case QB_TYPE_SINGLE:
                            console_write(" ");
                            sprintf(buf, "%.6g", value.data.single);
                            console_write(buf);
                            console_write(" ");
                            break;
                        case QB_TYPE_STRING:
                            console_write(value.data.string);
                            break;
                        default:
                            console_write("(unknown type)");
                            break;
                    }
                    
                    qb_value_free(&value);
                }
            }
            console_write("\n");
            break;
        }
        
        case AST_ASSIGNMENT: {
            qb_value_t value = interpreter_evaluate_expression(interp, stmt->data.assignment.expression);
            
            if (stmt->data.assignment.variable->type == AST_IDENTIFIER_EXPR) {
                const char *name = stmt->data.assignment.variable->data.identifier_expr.name;
                interpreter_set_variable(interp, name, value);
            }
            
            qb_value_free(&value);
            break;
        }
        
        default:
            // Other statements not implemented yet
            break;
    }
    
    return QB_OK;
}

qb_value_t interpreter_evaluate_expression(interpreter_t *interp, ast_node_t *expr) {
    qb_value_t result = {0};
    
    if (!expr) return result;
    
    switch (expr->type) {
        case AST_LITERAL_EXPR:
            return qb_value_copy(expr->data.literal_expr.value);
            
        case AST_IDENTIFIER_EXPR: {
            qb_variable_t *var = interpreter_get_variable(interp, expr->data.identifier_expr.name);
            if (var) {
                return qb_value_copy(var->value);
            }
            // Return zero if variable not found
            return qb_value_create_integer(0);
        }
        
        case AST_BINARY_EXPR: {
            qb_value_t left = interpreter_evaluate_expression(interp, expr->data.binary_expr.left);
            qb_value_t right = interpreter_evaluate_expression(interp, expr->data.binary_expr.right);
            
            switch (expr->data.binary_expr.operator) {
                case TOKEN_PLUS:
                    result = qb_value_add(left, right);
                    break;
                case TOKEN_MINUS:
                    result = qb_value_subtract(left, right);
                    break;
                case TOKEN_MULTIPLY:
                    result = qb_value_multiply(left, right);
                    break;
                case TOKEN_DIVIDE:
                    result = qb_value_divide(left, right);
                    break;
                case TOKEN_EQUAL:
                    result = qb_value_equal(left, right);
                    break;
                case TOKEN_LESS:
                    result = qb_value_less(left, right);
                    break;
                default:
                    result = qb_value_create_integer(0);
                    break;
            }
            
            qb_value_free(&left);
            qb_value_free(&right);
            break;
        }
        
        case AST_UNARY_EXPR: {
            qb_value_t operand = interpreter_evaluate_expression(interp, expr->data.unary_expr.operand);
            
            switch (expr->data.unary_expr.operator) {
                case TOKEN_MINUS:
                    if (operand.type == QB_TYPE_INTEGER) {
                        result = qb_value_create_integer(-operand.data.integer);
                    } else if (operand.type == QB_TYPE_SINGLE) {
                        result.type = QB_TYPE_SINGLE;
                        result.data.single = -operand.data.single;
                    }
                    break;
                case TOKEN_PLUS:
                    result = qb_value_copy(operand);
                    break;
                default:
                    result = qb_value_create_integer(0);
                    break;
            }
            
            qb_value_free(&operand);
            break;
        }
        
        default:
            result = qb_value_create_integer(0);
            break;
    }
    
    return result;
}

qb_variable_t* interpreter_get_variable(interpreter_t *interp, const char *name) {
    variable_table_t *table = interp->current_scope;
    
    while (table) {
        qb_variable_t *var = table->variables;
        while (var) {
            if (strcmp(var->name, name) == 0) {
                return var;
            }
            var = var->next;
        }
        table = table->parent;
    }
    
    return NULL;
}

qb_error_t interpreter_set_variable(interpreter_t *interp, const char *name, qb_value_t value) {
    qb_variable_t *var = interpreter_get_variable(interp, name);
    
    if (!var) {
        // Create new variable
        var = malloc(sizeof(qb_variable_t));
        if (!var) return QB_ERROR_OUT_OF_MEMORY;
        
        var->name = qb_strdup(name);
        var->is_global = (interp->current_scope == interp->globals);
        var->next = interp->current_scope->variables;
        interp->current_scope->variables = var;
    } else {
        // Free old value
        qb_value_free(&var->value);
    }
    
    var->value = qb_value_copy(value);
    return QB_OK;
}

variable_table_t* variable_table_create(variable_table_t *parent) {
    variable_table_t *table = malloc(sizeof(variable_table_t));
    if (!table) return NULL;
    
    table->variables = NULL;
    table->parent = parent;
    
    return table;
}

void variable_table_destroy(variable_table_t *table) {
    if (!table) return;
    
    qb_variable_t *var = table->variables;
    while (var) {
        qb_variable_t *next = var->next;
        free(var->name);
        qb_value_free(&var->value);
        free(var);
        var = next;
    }
    
    free(table);
}

qb_value_t qb_value_create_integer(int value) {
    qb_value_t result;
    result.type = QB_TYPE_INTEGER;
    result.data.integer = value;
    return result;
}

qb_value_t qb_value_create_string(const char *value) {
    qb_value_t result;
    result.type = QB_TYPE_STRING;
    result.data.string = qb_strdup(value);
    return result;
}

void qb_value_free(qb_value_t *value) {
    if (value->type == QB_TYPE_STRING && value->data.string) {
        free(value->data.string);
        value->data.string = NULL;
    }
}

qb_value_t qb_value_copy(qb_value_t value) {
    qb_value_t result = value;
    
    if (value.type == QB_TYPE_STRING && value.data.string) {
        result.data.string = qb_strdup(value.data.string);
    }
    
    return result;
}

bool qb_value_is_true(qb_value_t value) {
    switch (value.type) {
        case QB_TYPE_INTEGER:
            return value.data.integer != 0;
        case QB_TYPE_SINGLE:
            return value.data.single != 0.0f;
        case QB_TYPE_STRING:
            return value.data.string && strlen(value.data.string) > 0;
        default:
            return false;
    }
}

qb_value_t qb_value_add(qb_value_t left, qb_value_t right) {
    if (left.type == QB_TYPE_INTEGER && right.type == QB_TYPE_INTEGER) {
        return qb_value_create_integer(left.data.integer + right.data.integer);
    }
    
    if (left.type == QB_TYPE_STRING && right.type == QB_TYPE_STRING) {
        size_t len1 = strlen(left.data.string);
        size_t len2 = strlen(right.data.string);
        char *result = malloc(len1 + len2 + 1);
        strcpy(result, left.data.string);
        strcat(result, right.data.string);
        
        qb_value_t val;
        val.type = QB_TYPE_STRING;
        val.data.string = result;
        return val;
    }
    
    // Convert to float if mixed types
    float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
    float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
    
    qb_value_t result;
    result.type = QB_TYPE_SINGLE;
    result.data.single = left_val + right_val;
    return result;
}

qb_value_t qb_value_subtract(qb_value_t left, qb_value_t right) {
    if (left.type == QB_TYPE_INTEGER && right.type == QB_TYPE_INTEGER) {
        return qb_value_create_integer(left.data.integer - right.data.integer);
    }
    
    float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
    float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
    
    qb_value_t result;
    result.type = QB_TYPE_SINGLE;
    result.data.single = left_val - right_val;
    return result;
}

qb_value_t qb_value_multiply(qb_value_t left, qb_value_t right) {
    if (left.type == QB_TYPE_INTEGER && right.type == QB_TYPE_INTEGER) {
        return qb_value_create_integer(left.data.integer * right.data.integer);
    }
    
    float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
    float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
    
    qb_value_t result;
    result.type = QB_TYPE_SINGLE;
    result.data.single = left_val * right_val;
    return result;
}

qb_value_t qb_value_divide(qb_value_t left, qb_value_t right) {
    float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
    float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
    
    qb_value_t result;
    result.type = QB_TYPE_SINGLE;
    
    if (right_val == 0.0f) {
        result.data.single = 0.0f; // Handle division by zero
    } else {
        result.data.single = left_val / right_val;
    }
    
    return result;
}

qb_value_t qb_value_equal(qb_value_t left, qb_value_t right) {
    bool equal = false;
    
    if (left.type == QB_TYPE_INTEGER && right.type == QB_TYPE_INTEGER) {
        equal = left.data.integer == right.data.integer;
    } else if (left.type == QB_TYPE_STRING && right.type == QB_TYPE_STRING) {
        equal = strcmp(left.data.string, right.data.string) == 0;
    } else {
        float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
        float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
        equal = left_val == right_val;
    }
    
    return qb_value_create_integer(equal ? -1 : 0); // BASIC uses -1 for true
}

qb_value_t qb_value_less(qb_value_t left, qb_value_t right) {
    bool less = false;
    
    if (left.type == QB_TYPE_INTEGER && right.type == QB_TYPE_INTEGER) {
        less = left.data.integer < right.data.integer;
    } else if (left.type == QB_TYPE_STRING && right.type == QB_TYPE_STRING) {
        less = strcmp(left.data.string, right.data.string) < 0;
    } else {
        float left_val = (left.type == QB_TYPE_INTEGER) ? left.data.integer : left.data.single;
        float right_val = (right.type == QB_TYPE_INTEGER) ? right.data.integer : right.data.single;
        less = left_val < right_val;
    }
    
    return qb_value_create_integer(less ? -1 : 0); // BASIC uses -1 for true
}
