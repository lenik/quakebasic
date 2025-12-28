#ifndef COMPILER_H
#define COMPILER_H

#include "qb_types.h"
#include "ast.h"
#include <stdio.h>

// Compiler target architectures
typedef enum {
    COMPILER_TARGET_X86_REAL,      // x86 16-bit real mode
    COMPILER_TARGET_X86_PROT,      // x86 32-bit protected mode
    COMPILER_TARGET_X86_LONG,      // x86 64-bit long mode
    COMPILER_TARGET_ARM_THUMB,     // ARM Thumb mode
    COMPILER_TARGET_ARM_ARM,       // ARM 32-bit mode
    COMPILER_TARGET_ARM64,         // ARM 64-bit mode
    COMPILER_TARGET_RISCV32,       // RISC-V 32-bit
    COMPILER_TARGET_RISCV64        // RISC-V 64-bit
} compiler_target_t;

// Binary code buffer
typedef struct {
    uint8_t *data;
    size_t size;
    size_t capacity;
    size_t pc;  // Program counter for current position
} code_buffer_t;

// Architecture-specific info for direct binary compilation
typedef struct {
    const char *name;
    int word_size;          // 2 for 16-bit, 4 for 32-bit, 8 for 64-bit
    int pointer_size;       // Size of pointers in bytes
    bool little_endian;     // Byte order
    const char *host_arch;  // Host architecture string for testing
} arch_info_t;

// Compiler options
typedef struct {
    compiler_target_t target;
    bool debug_info;
    bool optimize;
    char *output_file;
    char *temp_dir;
} compiler_options_t;

// Compiler context
typedef struct {
    compiler_options_t options;
    arch_info_t *arch_info;
    code_buffer_t code;
    int label_counter;
    int temp_counter;
    bool had_error;
    char *error_message;
} compiler_t;

// Compiler functions
qb_error_t compiler_init(compiler_t *compiler, compiler_options_t *options);
void compiler_shutdown(compiler_t *compiler);
qb_error_t compiler_compile_program(compiler_t *compiler, ast_node_t *program);
qb_error_t compiler_write_binary(compiler_t *compiler, const char *output_file);

// Code buffer functions
qb_error_t code_buffer_init(code_buffer_t *buffer, size_t initial_capacity);
void code_buffer_free(code_buffer_t *buffer);
qb_error_t code_buffer_emit_byte(code_buffer_t *buffer, uint8_t byte);
qb_error_t code_buffer_emit_word(code_buffer_t *buffer, uint16_t word, bool little_endian);
qb_error_t code_buffer_emit_dword(code_buffer_t *buffer, uint32_t dword, bool little_endian);
qb_error_t code_buffer_emit_qword(code_buffer_t *buffer, uint64_t qword, bool little_endian);

// Binary code generation functions
void compiler_emit_statement(compiler_t *compiler, ast_node_t *stmt);
void compiler_emit_expression(compiler_t *compiler, ast_node_t *expr);
void compiler_emit_print_statement(compiler_t *compiler, ast_node_t *stmt);
void compiler_emit_assignment(compiler_t *compiler, ast_node_t *stmt);

// Architecture-specific code generation
void compiler_emit_x86_real_code(compiler_t *compiler, ast_node_t *program);
void compiler_emit_x86_prot_code(compiler_t *compiler, ast_node_t *program);
void compiler_emit_x86_long_code(compiler_t *compiler, ast_node_t *program);
void compiler_emit_arm_code(compiler_t *compiler, ast_node_t *program);

// Architecture functions
arch_info_t* compiler_get_arch_info(compiler_target_t target);
const char* compiler_get_target_name(compiler_target_t target);
bool compiler_can_run_on_host(compiler_target_t target);

// Utility functions
char* compiler_get_temp_var(compiler_t *compiler);
char* compiler_get_label(compiler_t *compiler);
void compiler_error(compiler_t *compiler, const char *message);

#endif // COMPILER_H
