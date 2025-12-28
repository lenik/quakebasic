#ifndef QB_TYPES_H
#define QB_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// QuakeBasic data types
typedef enum {
    QB_TYPE_INTEGER,
    QB_TYPE_LONG,
    QB_TYPE_SINGLE,
    QB_TYPE_DOUBLE,
    QB_TYPE_STRING,
    QB_TYPE_UDT,
    QB_TYPE_ARRAY
} qb_type_t;

// Value structure for runtime values
typedef struct qb_value {
    qb_type_t type;
    union {
        int16_t integer;
        int32_t long_val;
        float single;
        double double_val;
        char *string;
        void *udt_ptr;
        struct qb_array *array;
    } data;
} qb_value_t;

// Array structure
typedef struct qb_array {
    qb_type_t element_type;
    int dimensions;
    int *bounds;
    void *data;
    size_t element_size;
    size_t total_elements;
} qb_array_t;

// Variable structure
typedef struct qb_variable {
    char *name;
    qb_value_t value;
    bool is_global;
    struct qb_variable *next;
} qb_variable_t;

// Error codes
typedef enum {
    QB_OK = 0,
    QB_ERROR_SYNTAX,
    QB_ERROR_RUNTIME,
    QB_ERROR_TYPE_MISMATCH,
    QB_ERROR_OUT_OF_MEMORY,
    QB_ERROR_DIVISION_BY_ZERO,
    QB_ERROR_FILE_NOT_FOUND,
    QB_ERROR_INVALID_ARGUMENT
} qb_error_t;

#endif // QB_TYPES_H
