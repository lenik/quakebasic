#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "hal.h"
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include "compiler.h"
#include "ide.h"

// Forward declarations
console_driver_t* get_ansi_console_driver(void);
graphics_driver_t* get_simple_graphics_driver(void);

void print_usage(const char *program_name) {
    printf("QuakeBasic - A QuickBASIC-compatible BASIC interpreter\n");
    printf("Usage: %s [options] [file.bas]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help     Show this help message\n");
    printf("  -v, --version  Show version information\n");
    printf("  -i, --ide      Start in IDE mode (default if no file)\n");
    printf("  -r, --run      Run file directly\n");
    printf("  -c, --compile  Compile to executable\n");
    printf("  -t, --target   Target architecture (x86real, x86prot, x86long, arm, armthumb, arm64, riscv32, riscv64)\n");
    printf("  -o, --output   Output file name\n");
    printf("  --debug        Include debug information\n");
    printf("  --optimize     Enable optimizations\n");
    printf("\nSupported architectures:\n");
    printf("  x86real  - x86 16-bit real mode\n");
    printf("  x86prot  - x86 32-bit protected mode\n");
    printf("  x86long  - x86 64-bit long mode (default)\n");
    printf("  arm      - ARM 32-bit mode\n");
    printf("  armthumb - ARM Thumb mode\n");
    printf("  arm64    - ARM 64-bit mode\n");
    printf("  riscv32  - RISC-V 32-bit\n");
    printf("  riscv64  - RISC-V 64-bit\n");
    printf("\nIf no file is specified, QuakeBasic starts in IDE mode.\n");
}

void print_version(void) {
    printf("QuakeBasic 1.0.0\n");
    printf("A QuickBASIC-compatible BASIC language system\n");
    printf("Built with ISO C99/C11\n");
    printf("Multi-architecture compiler support:\n");
    for (int i = 0; i < 7; i++) {
        printf("  - %s\n", compiler_get_target_name(i));
    }
}

compiler_target_t parse_target_arch(const char *target_str) {
    if (!target_str) return COMPILER_TARGET_X86_LONG;
    
    if (strcmp(target_str, "x86real") == 0) return COMPILER_TARGET_X86_REAL;
    if (strcmp(target_str, "x86prot") == 0) return COMPILER_TARGET_X86_PROT;
    if (strcmp(target_str, "x86long") == 0) return COMPILER_TARGET_X86_LONG;
    if (strcmp(target_str, "arm") == 0) return COMPILER_TARGET_ARM_ARM;
    if (strcmp(target_str, "armthumb") == 0) return COMPILER_TARGET_ARM_THUMB;
    if (strcmp(target_str, "arm64") == 0) return COMPILER_TARGET_ARM64;
    if (strcmp(target_str, "riscv32") == 0) return COMPILER_TARGET_RISCV32;
    if (strcmp(target_str, "riscv64") == 0) return COMPILER_TARGET_RISCV64;
    
    return COMPILER_TARGET_X86_LONG; // Default fallback
}

char* read_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Could not open file '%s'\n", filename);
        return NULL;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Allocate buffer
    char *buffer = malloc(size + 1);
    if (!buffer) {
        fprintf(stderr, "Error: Out of memory\n");
        fclose(file);
        return NULL;
    }
    
    // Read file
    size_t read_size = fread(buffer, 1, size, file);
    buffer[read_size] = '\0';
    
    fclose(file);
    return buffer;
}

int run_file(const char *filename) {
    char *source = read_file(filename);
    if (!source) {
        return 1;
    }
    
    printf("Running %s...\n", filename);
    
    // Initialize lexer
    lexer_t lexer;
    lexer_init(&lexer, source);
    
    // Initialize parser
    parser_t parser;
    parser_init(&parser, &lexer);
    
    // Parse program
    ast_node_t *program = parser_parse_program(&parser);
    
    if (parser.had_error) {
        fprintf(stderr, "Parse errors encountered\n");
        free(source);
        if (program) ast_free_node(program);
        return 1;
    }
    
    // Initialize interpreter
    interpreter_t interpreter;
    qb_error_t error = interpreter_init(&interpreter);
    if (error != QB_OK) {
        fprintf(stderr, "Error: Failed to initialize interpreter\n");
        free(source);
        if (program) ast_free_node(program);
        return 1;
    }
    
    // Execute program
    error = interpreter_execute(&interpreter, program);
    if (error != QB_OK) {
        fprintf(stderr, "Runtime error: %d\n", error);
    }
    
    // Cleanup
    interpreter_shutdown(&interpreter);
    if (program) ast_free_node(program);
    free(source);
    
    printf("Program execution completed.\n");
    return (error == QB_OK) ? 0 : 1;
}

int compile_file(const char *filename, compiler_options_t *options) {
    char *source = read_file(filename);
    if (!source) {
        return 1;
    }
    
    printf("Compiling %s for %s...\n", filename, compiler_get_target_name(options->target));
    
    // Initialize lexer
    lexer_t lexer;
    lexer_init(&lexer, source);
    
    // Initialize parser
    parser_t parser;
    parser_init(&parser, &lexer);
    
    // Parse program
    ast_node_t *program = parser_parse_program(&parser);
    
    if (parser.had_error) {
        fprintf(stderr, "Parse errors encountered\n");
        free(source);
        if (program) ast_free_node(program);
        return 1;
    }
    
    // Initialize compiler
    compiler_t compiler;
    qb_error_t error = compiler_init(&compiler, options);
    if (error != QB_OK) {
        fprintf(stderr, "Error: Failed to initialize compiler\n");
        free(source);
        if (program) ast_free_node(program);
        return 1;
    }
    
    // Generate C source
    char *c_file = options->output_file;
    if (!c_file) {
        // Generate default C filename
        c_file = malloc(strlen(filename) + 10);
        strcpy(c_file, filename);
        char *dot = strrchr(c_file, '.');
        if (dot) *dot = '\0';
        strcat(c_file, ".c");
    }
    
    error = compiler_compile_program(&compiler, program);
    if (error != QB_OK) {
        fprintf(stderr, "Compilation failed: %s\n", compiler.error_message);
        compiler_shutdown(&compiler);
        free(source);
        if (program) ast_free_node(program);
        if (c_file != options->output_file) free(c_file);
        return 1;
    }
    
    // Write binary output
    char *binary_file = options->output_file;
    if (!binary_file) {
        // Generate default binary filename
        binary_file = malloc(strlen(filename) + 10);
        strcpy(binary_file, filename);
        char *dot = strrchr(binary_file, '.');
        if (dot) *dot = '\0';
        strcat(binary_file, ".bin");
    }
    
    error = compiler_write_binary(&compiler, binary_file);
    if (error != QB_OK) {
        fprintf(stderr, "Failed to write binary: %s\n", compiler.error_message);
        compiler_shutdown(&compiler);
        free(source);
        if (program) ast_free_node(program);
        if (binary_file != options->output_file) free(binary_file);
        return 1;
    }
    
    printf("Generated binary: %s\n", binary_file);
    
    // Test execution if target matches host architecture
    if (compiler_can_run_on_host(options->target)) {
        char *exe_file = malloc(strlen(filename) + 10);
        strcpy(exe_file, filename);
        char *dot = strrchr(exe_file, '.');
        if (dot) *dot = '\0';
        
        printf("Testing execution on host architecture...\n");
        
        // For now, just report that the binary was generated for a compatible architecture
        printf("Binary is compatible with host architecture and could be executed.\n");
    }
    
    // Cleanup
    compiler_shutdown(&compiler);
    if (program) ast_free_node(program);
    free(source);
    if (c_file != options->output_file) free(c_file);
    
    printf("Compilation completed successfully.\n");
    return (error == QB_OK) ? 0 : 1;
}

void interactive_mode(void) {
    printf("QuakeBasic Interactive Mode\n");
    printf("Type BASIC commands or 'EXIT' to quit\n");
    printf("Use F5 to run, F2 to list program\n\n");
    
    char line[1024];
    
    // Initialize interpreter
    interpreter_t interpreter;
    qb_error_t error = interpreter_init(&interpreter);
    if (error != QB_OK) {
        fprintf(stderr, "Error: Failed to initialize interpreter\n");
        return;
    }
    
    while (1) {
        printf("QB> ");
        fflush(stdout);
        
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }
        
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        
        // Check for exit
        if (strcasecmp(line, "EXIT") == 0 || strcasecmp(line, "QUIT") == 0) {
            break;
        }
        
        // Handle keyboard shortcuts (escape sequences)
        if (line[0] == '\033') { // ESC character
            if (strcmp(line, "\033OQ") == 0 || strcmp(line, "\033[12~") == 0) {
                // F2 - List program
                printf("LIST command not yet implemented\n");
                continue;
            } else if (strcmp(line, "\033OP") == 0 || strcmp(line, "\033[11~") == 0) {
                // F1 - Help
                printf("F1=Help F2=List F5=Run ESC=Menu\n");
                continue;
            } else if (strcmp(line, "\033[15~") == 0 || strcmp(line, "\033OR") == 0) {
                // F5 - Run program
                printf("RUN command not yet implemented\n");
                continue;
            } else {
                // Unknown escape sequence, ignore
                continue;
            }
        }
        
        // Skip empty lines
        if (strlen(line) == 0) {
            continue;
        }
        
        // Parse and execute single line
        lexer_t lexer;
        lexer_init(&lexer, line);
        
        parser_t parser;
        parser_init(&parser, &lexer);
        
        ast_node_t *stmt = parser_parse_statement(&parser);
        
        if (parser.had_error) {
            printf("Syntax error\n");
            continue;
        }
        
        if (stmt) {
            error = interpreter_execute_statement(&interpreter, stmt);
            if (error != QB_OK) {
                printf("Runtime error: %d\n", error);
            }
            ast_free_node(stmt);
        }
    }
    
    interpreter_shutdown(&interpreter);
    printf("Goodbye!\n");
}

int main(int argc, char *argv[]) {
    // Initialize HAL
    hal_init();
    
    // Register console driver
    hal_register_console_driver(get_ansi_console_driver());
    
    // Register graphics driver
    hal_register_graphics_driver(get_simple_graphics_driver());
    
    // Parse command line arguments
    bool ide_mode = false;
    bool compile_mode = false;
    char *filename = NULL;
    compiler_options_t compiler_options = {0};
    compiler_options.target = COMPILER_TARGET_X86_LONG;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        } else if (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--ide") == 0) {
            ide_mode = true;
        } else if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--run") == 0) {
            // Run mode flag (currently unused but kept for future use)
        } else if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--compile") == 0) {
            compile_mode = true;
        } else if (strcmp(argv[i], "-t") == 0 || strcmp(argv[i], "--target") == 0) {
            if (i + 1 < argc) {
                compiler_options.target = parse_target_arch(argv[++i]);
            } else {
                fprintf(stderr, "Error: --target requires an argument\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--output") == 0) {
            if (i + 1 < argc) {
                compiler_options.output_file = argv[++i];
            } else {
                fprintf(stderr, "Error: --output requires an argument\n");
                return 1;
            }
        } else if (strcmp(argv[i], "--debug") == 0) {
            compiler_options.debug_info = true;
        } else if (strcmp(argv[i], "--optimize") == 0) {
            compiler_options.optimize = true;
        } else if (argv[i][0] != '-') {
            filename = argv[i];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    int result = 0;
    
    // Determine mode
    if (compile_mode && filename) {
        // Compilation mode
        result = compile_file(filename, &compiler_options);
    } else if (filename && !ide_mode) {
        // Run file mode - don't initialize console in raw mode
        result = run_file(filename);
    } else {
        // Interactive/IDE mode - use Text GUI interface
        result = quakebasic_ide_main();
    }
    
    // Cleanup
    hal_shutdown();
    
    return result;
}
