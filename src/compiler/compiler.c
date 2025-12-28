#include "compiler.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

// Architecture definitions for direct binary compilation
static arch_info_t arch_table[] = {
    {
        .name = "x86 Real Mode (16-bit)",
        .word_size = 2,
        .pointer_size = 2,
        .little_endian = true,
        .host_arch = "x86_64"
    },
    {
        .name = "x86 Protected Mode (32-bit)",
        .word_size = 4,
        .pointer_size = 4,
        .little_endian = true,
        .host_arch = "x86_64"
    },
    {
        .name = "x86 Long Mode (64-bit)",
        .word_size = 8,
        .pointer_size = 8,
        .little_endian = true,
        .host_arch = "x86_64"
    },
    {
        .name = "ARM Thumb Mode",
        .word_size = 2,
        .pointer_size = 4,
        .little_endian = true,
        .host_arch = "arm"
    },
    {
        .name = "ARM 32-bit Mode",
        .word_size = 4,
        .pointer_size = 4,
        .little_endian = true,
        .host_arch = "arm"
    },
    {
        .name = "ARM 64-bit Mode",
        .word_size = 8,
        .pointer_size = 8,
        .little_endian = true,
        .host_arch = "aarch64"
    },
    {
        .name = "RISC-V 32-bit",
        .word_size = 4,
        .pointer_size = 4,
        .little_endian = true,
        .host_arch = "riscv32"
    },
    {
        .name = "RISC-V 64-bit",
        .word_size = 8,
        .pointer_size = 8,
        .little_endian = true,
        .host_arch = "riscv64"
    }
};

qb_error_t compiler_init(compiler_t *compiler, compiler_options_t *options) {
    memset(compiler, 0, sizeof(compiler_t));
    
    if (options) {
        compiler->options = *options;
    } else {
        // Default options
        compiler->options.target = COMPILER_TARGET_X86_LONG;
        compiler->options.debug_info = false;
        compiler->options.optimize = false;
        compiler->options.output_file = qb_strdup("output.bin");
        compiler->options.temp_dir = qb_strdup("/tmp");
    }
    
    // Get architecture information
    compiler->arch_info = compiler_get_arch_info(compiler->options.target);
    if (!compiler->arch_info) {
        compiler_error(compiler, "Unsupported target architecture");
        return QB_ERROR_INVALID_ARGUMENT;
    }
    
    // Initialize code buffer
    qb_error_t result = code_buffer_init(&compiler->code, 4096);
    if (result != QB_OK) {
        compiler_error(compiler, "Failed to initialize code buffer");
        return result;
    }
    
    compiler->label_counter = 0;
    compiler->temp_counter = 0;
    compiler->had_error = false;
    compiler->error_message = NULL;
    
    return QB_OK;
}

void compiler_shutdown(compiler_t *compiler) {
    code_buffer_free(&compiler->code);
    
    if (compiler->options.output_file) {
        free(compiler->options.output_file);
    }
    if (compiler->options.temp_dir) {
        free(compiler->options.temp_dir);
    }
    if (compiler->error_message) {
        free(compiler->error_message);
    }
}

// Code buffer functions
qb_error_t code_buffer_init(code_buffer_t *buffer, size_t initial_capacity) {
    buffer->data = malloc(initial_capacity);
    if (!buffer->data) {
        return QB_ERROR_OUT_OF_MEMORY;
    }
    buffer->size = 0;
    buffer->capacity = initial_capacity;
    buffer->pc = 0;
    return QB_OK;
}

void code_buffer_free(code_buffer_t *buffer) {
    if (buffer->data) {
        free(buffer->data);
        buffer->data = NULL;
    }
    buffer->size = 0;
    buffer->capacity = 0;
    buffer->pc = 0;
}

static qb_error_t code_buffer_ensure_capacity(code_buffer_t *buffer, size_t needed) {
    if (buffer->size + needed <= buffer->capacity) {
        return QB_OK;
    }
    
    size_t new_capacity = buffer->capacity * 2;
    while (new_capacity < buffer->size + needed) {
        new_capacity *= 2;
    }
    
    uint8_t *new_data = realloc(buffer->data, new_capacity);
    if (!new_data) {
        return QB_ERROR_OUT_OF_MEMORY;
    }
    
    buffer->data = new_data;
    buffer->capacity = new_capacity;
    return QB_OK;
}

qb_error_t code_buffer_emit_byte(code_buffer_t *buffer, uint8_t byte) {
    qb_error_t result = code_buffer_ensure_capacity(buffer, 1);
    if (result != QB_OK) return result;
    
    buffer->data[buffer->size++] = byte;
    return QB_OK;
}

qb_error_t code_buffer_emit_word(code_buffer_t *buffer, uint16_t word, bool little_endian) {
    qb_error_t result = code_buffer_ensure_capacity(buffer, 2);
    if (result != QB_OK) return result;
    
    if (little_endian) {
        buffer->data[buffer->size++] = word & 0xFF;
        buffer->data[buffer->size++] = (word >> 8) & 0xFF;
    } else {
        buffer->data[buffer->size++] = (word >> 8) & 0xFF;
        buffer->data[buffer->size++] = word & 0xFF;
    }
    return QB_OK;
}

qb_error_t code_buffer_emit_dword(code_buffer_t *buffer, uint32_t dword, bool little_endian) {
    qb_error_t result = code_buffer_ensure_capacity(buffer, 4);
    if (result != QB_OK) return result;
    
    if (little_endian) {
        buffer->data[buffer->size++] = dword & 0xFF;
        buffer->data[buffer->size++] = (dword >> 8) & 0xFF;
        buffer->data[buffer->size++] = (dword >> 16) & 0xFF;
        buffer->data[buffer->size++] = (dword >> 24) & 0xFF;
    } else {
        buffer->data[buffer->size++] = (dword >> 24) & 0xFF;
        buffer->data[buffer->size++] = (dword >> 16) & 0xFF;
        buffer->data[buffer->size++] = (dword >> 8) & 0xFF;
        buffer->data[buffer->size++] = dword & 0xFF;
    }
    return QB_OK;
}

qb_error_t code_buffer_emit_qword(code_buffer_t *buffer, uint64_t qword, bool little_endian) {
    qb_error_t result = code_buffer_ensure_capacity(buffer, 8);
    if (result != QB_OK) return result;
    
    if (little_endian) {
        for (int i = 0; i < 8; i++) {
            buffer->data[buffer->size++] = (qword >> (i * 8)) & 0xFF;
        }
    } else {
        for (int i = 7; i >= 0; i--) {
            buffer->data[buffer->size++] = (qword >> (i * 8)) & 0xFF;
        }
    }
    return QB_OK;
}

qb_error_t compiler_compile_program(compiler_t *compiler, ast_node_t *program) {
    if (!program || program->type != AST_STATEMENT_LIST) {
        compiler_error(compiler, "Invalid program AST");
        return QB_ERROR_INVALID_ARGUMENT;
    }
    
    // Generate binary code based on target architecture
    switch (compiler->options.target) {
        case COMPILER_TARGET_X86_REAL:
            compiler_emit_x86_real_code(compiler, program);
            break;
        case COMPILER_TARGET_X86_PROT:
            compiler_emit_x86_prot_code(compiler, program);
            break;
        case COMPILER_TARGET_X86_LONG:
            compiler_emit_x86_long_code(compiler, program);
            break;
        case COMPILER_TARGET_ARM_THUMB:
        case COMPILER_TARGET_ARM_ARM:
        case COMPILER_TARGET_ARM64:
            compiler_emit_arm_code(compiler, program);
            break;
        default:
            compiler_error(compiler, "Unsupported target architecture for binary compilation");
            return QB_ERROR_INVALID_ARGUMENT;
    }
    
    if (compiler->had_error) {
        return QB_ERROR_RUNTIME;
    }
    
    return QB_OK;
}

qb_error_t compiler_write_binary(compiler_t *compiler, const char *output_file) {
    FILE *file = fopen(output_file, "wb");
    if (!file) {
        compiler_error(compiler, "Failed to open output file for writing");
        return QB_ERROR_FILE_NOT_FOUND;
    }
    
    size_t written = fwrite(compiler->code.data, 1, compiler->code.size, file);
    fclose(file);
    
    if (written != compiler->code.size) {
        compiler_error(compiler, "Failed to write complete binary to file");
        return QB_ERROR_RUNTIME;
    }
    
    return QB_OK;
}

// Architecture-specific code generation functions
void compiler_emit_x86_real_code(compiler_t *compiler, ast_node_t *program) {
    // x86 16-bit real mode binary generation
    // Simple DOS .COM format for demonstration
    
    // DOS .COM header (none needed, direct execution at 0x100)
    compiler->code.pc = 0x100; // DOS .COM load address
    
    // Emit simple x86 16-bit code for each statement
    for (int i = 0; i < program->data.list.count; i++) {
        compiler_emit_statement(compiler, program->data.list.items[i]);
    }
    
    // Exit program: MOV AH, 4Ch; INT 21h
    code_buffer_emit_byte(&compiler->code, 0xB4); // MOV AH,
    code_buffer_emit_byte(&compiler->code, 0x4C); // 4Ch
    code_buffer_emit_byte(&compiler->code, 0xCD); // INT
    code_buffer_emit_byte(&compiler->code, 0x21); // 21h
}

void compiler_emit_x86_prot_code(compiler_t *compiler, ast_node_t *program) {
    // x86 32-bit protected mode binary generation
    // Simple flat binary format
    
    // Emit 32-bit x86 code for each statement
    for (int i = 0; i < program->data.list.count; i++) {
        compiler_emit_statement(compiler, program->data.list.items[i]);
    }
    
    // Exit: MOV EAX, 1; INT 80h (Linux syscall)
    code_buffer_emit_byte(&compiler->code, 0xB8); // MOV EAX,
    code_buffer_emit_dword(&compiler->code, 1, true); // 1 (exit syscall)
    code_buffer_emit_byte(&compiler->code, 0xCD); // INT
    code_buffer_emit_byte(&compiler->code, 0x80); // 80h
}

void compiler_emit_x86_long_code(compiler_t *compiler, ast_node_t *program) {
    // x86 64-bit long mode binary generation
    // Simple flat binary format
    
    // Emit 64-bit x86 code for each statement
    for (int i = 0; i < program->data.list.count; i++) {
        compiler_emit_statement(compiler, program->data.list.items[i]);
    }
    
    // Exit: MOV RAX, 60; MOV RDI, 0; SYSCALL
    code_buffer_emit_byte(&compiler->code, 0x48); // REX.W prefix
    code_buffer_emit_byte(&compiler->code, 0xC7); // MOV r/m64, imm32
    code_buffer_emit_byte(&compiler->code, 0xC0); // RAX
    code_buffer_emit_dword(&compiler->code, 60, true); // exit syscall number
    
    code_buffer_emit_byte(&compiler->code, 0x48); // REX.W prefix
    code_buffer_emit_byte(&compiler->code, 0xC7); // MOV r/m64, imm32
    code_buffer_emit_byte(&compiler->code, 0xC7); // RDI
    code_buffer_emit_dword(&compiler->code, 0, true); // exit code
    
    code_buffer_emit_byte(&compiler->code, 0x0F); // SYSCALL
    code_buffer_emit_byte(&compiler->code, 0x05);
}

void compiler_emit_arm_code(compiler_t *compiler, ast_node_t *program) {
    // ARM binary generation (simplified)
    
    // Emit ARM code for each statement
    for (int i = 0; i < program->data.list.count; i++) {
        compiler_emit_statement(compiler, program->data.list.items[i]);
    }
    
    // Exit: MOV R7, #1; SWI 0 (ARM Linux syscall)
    if (compiler->options.target == COMPILER_TARGET_ARM_THUMB) {
        // Thumb mode instructions (16-bit)
        code_buffer_emit_word(&compiler->code, 0x2701, true); // MOV R7, #1
        code_buffer_emit_word(&compiler->code, 0xDF00, true); // SWI 0
    } else {
        // ARM mode instructions (32-bit)
        code_buffer_emit_dword(&compiler->code, 0xE3A07001, true); // MOV R7, #1
        code_buffer_emit_dword(&compiler->code, 0xEF000000, true); // SWI 0
    }
}

// Binary statement code generation
void compiler_emit_statement(compiler_t *compiler, ast_node_t *stmt) {
    if (!stmt) return;
    
    switch (stmt->type) {
        case AST_PRINT_STMT:
            compiler_emit_print_statement(compiler, stmt);
            break;
        case AST_ASSIGNMENT:
            compiler_emit_assignment(compiler, stmt);
            break;
        default:
            // For now, emit NOP for unsupported statements
            code_buffer_emit_byte(&compiler->code, 0x90); // x86 NOP
            break;
    }
}

void compiler_emit_print_statement(compiler_t *compiler, ast_node_t *stmt) {
    // For demonstration, emit simple syscall to print
    // This is a simplified implementation - real implementation would be more complex
    
    switch (compiler->options.target) {
        case COMPILER_TARGET_X86_LONG:
            // x86_64 Linux write syscall: write(1, "Hello", 5)
            // MOV RAX, 1 (write syscall)
            code_buffer_emit_byte(&compiler->code, 0x48);
            code_buffer_emit_byte(&compiler->code, 0xC7);
            code_buffer_emit_byte(&compiler->code, 0xC0);
            code_buffer_emit_dword(&compiler->code, 1, true);
            
            // MOV RDI, 1 (stdout)
            code_buffer_emit_byte(&compiler->code, 0x48);
            code_buffer_emit_byte(&compiler->code, 0xC7);
            code_buffer_emit_byte(&compiler->code, 0xC7);
            code_buffer_emit_dword(&compiler->code, 1, true);
            
            // For simplicity, just emit a syscall
            code_buffer_emit_byte(&compiler->code, 0x0F);
            code_buffer_emit_byte(&compiler->code, 0x05);
            break;
            
        default:
            // Emit NOP for other architectures for now
            code_buffer_emit_byte(&compiler->code, 0x90);
            break;
    }
}

void compiler_emit_assignment(compiler_t *compiler, ast_node_t *stmt) {
    // For demonstration, emit simple register assignment
    
    switch (compiler->options.target) {
        case COMPILER_TARGET_X86_LONG:
            // MOV RAX, immediate value (simplified)
            code_buffer_emit_byte(&compiler->code, 0x48);
            code_buffer_emit_byte(&compiler->code, 0xC7);
            code_buffer_emit_byte(&compiler->code, 0xC0);
            code_buffer_emit_dword(&compiler->code, 42, true); // Example value
            break;
            
        default:
            // Emit NOP for other architectures for now
            code_buffer_emit_byte(&compiler->code, 0x90);
            break;
    }
}

// Architecture functions
arch_info_t* compiler_get_arch_info(compiler_target_t target) {
    if (target >= 0 && target < (int)(sizeof(arch_table) / sizeof(arch_table[0]))) {
        return &arch_table[target];
    }
    return NULL;
}

bool compiler_can_run_on_host(compiler_target_t target) {
    arch_info_t *arch = compiler_get_arch_info(target);
    if (!arch) return false;
    
    // Simple host architecture detection
    #if defined(__x86_64__) || defined(_M_X64)
        return (target == COMPILER_TARGET_X86_LONG || 
                target == COMPILER_TARGET_X86_PROT ||
                target == COMPILER_TARGET_X86_REAL);
    #elif defined(__i386__) || defined(_M_IX86)
        return (target == COMPILER_TARGET_X86_PROT ||
                target == COMPILER_TARGET_X86_REAL);
    #elif defined(__aarch64__)
        return (target == COMPILER_TARGET_ARM64);
    #elif defined(__arm__)
        return (target == COMPILER_TARGET_ARM_ARM ||
                target == COMPILER_TARGET_ARM_THUMB);
    #else
        return false;
    #endif
}

// Utility functions
char* compiler_get_temp_var(compiler_t *compiler) {
    char *var = malloc(32);
    snprintf(var, 32, "temp_%d", compiler->temp_counter++);
    return var;
}

char* compiler_get_label(compiler_t *compiler) {
    char *label = malloc(32);
    snprintf(label, 32, "label_%d", compiler->label_counter++);
    return label;
}

void compiler_error(compiler_t *compiler, const char *message) {
    compiler->had_error = true;
    if (compiler->error_message) {
        free(compiler->error_message);
    }
    compiler->error_message = qb_strdup(message);
}

// Expression handling for binary compilation (simplified for now)
void compiler_emit_expression(compiler_t *compiler, ast_node_t *expr) {
    // For binary compilation, expressions are handled differently
    // This is a placeholder - real implementation would emit binary code
    (void)compiler;
    (void)expr;
}

const char* compiler_get_target_name(compiler_target_t target) {
    arch_info_t *arch = compiler_get_arch_info(target);
    return arch ? arch->name : "Unknown";
}
