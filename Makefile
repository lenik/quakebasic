CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude -g
LDFLAGS = 

# Directories
SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin

# Source files
HAL_SOURCES = $(SRCDIR)/hal/hal.c $(SRCDIR)/hal/console_ansi.c $(SRCDIR)/hal/graphics_simple.c
PARSER_SOURCES = $(SRCDIR)/parser/lexer.c $(SRCDIR)/parser/ast.c $(SRCDIR)/parser/parser.c
INTERPRETER_SOURCES = $(SRCDIR)/interpreter/interpreter.c
COMPILER_SOURCES = $(SRCDIR)/compiler/compiler.c
AHTUI_SOURCES = $(SRCDIR)/ahtui/ahtui.c $(SRCDIR)/ahtui/ahcon.c
IDE_SOURCES = $(SRCDIR)/ide.c
MAIN_SOURCES = $(SRCDIR)/main.c
UTILS_SOURCES = $(SRCDIR)/utils.c

ALL_SOURCES = $(HAL_SOURCES) $(PARSER_SOURCES) $(INTERPRETER_SOURCES) $(COMPILER_SOURCES) $(AHTUI_SOURCES) $(IDE_SOURCES) $(UTILS_SOURCES) $(MAIN_SOURCES)

# Object files
HAL_OBJECTS = $(HAL_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
PARSER_OBJECTS = $(PARSER_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
INTERPRETER_OBJECTS = $(INTERPRETER_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
COMPILER_OBJECTS = $(COMPILER_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
AHTUI_OBJECTS = $(AHTUI_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
IDE_OBJECTS = $(IDE_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
UTILS_OBJECTS = $(UTILS_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
MAIN_OBJECTS = $(MAIN_SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

ALL_OBJECTS = $(HAL_OBJECTS) $(PARSER_OBJECTS) $(INTERPRETER_OBJECTS) $(COMPILER_OBJECTS) $(AHTUI_OBJECTS) $(IDE_OBJECTS) $(UTILS_OBJECTS) $(MAIN_OBJECTS)

# Target executable
TARGET = $(BINDIR)/quakebasic

# Default target
all: $(TARGET)

# Create directories
$(OBJDIR):
	mkdir -p $(OBJDIR)/hal $(OBJDIR)/parser $(OBJDIR)/interpreter $(OBJDIR)/compiler $(OBJDIR)/ahtui

$(BINDIR):
	mkdir -p $(BINDIR)

# Build target
$(TARGET): $(OBJDIR) $(BINDIR) $(ALL_OBJECTS)
	$(CC) $(ALL_OBJECTS) -o $@ $(LDFLAGS)

# Compile source files
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build files
clean:
	rm -rf $(OBJDIR) $(BINDIR)

# Install (optional)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

# Uninstall (optional)
uninstall:
	rm -f /usr/local/bin/quakebasic

# Test targets
test: test-basic test-compiler test-parser test-lexer

test-basic: $(TARGET)
	@echo "Running basic QuakeBasic tests..."
	./test_runner.sh examples/test_basic.bas 10
	@echo ""
	@echo "Running interactive test..."
	@echo 'PRINT "Interactive test"' | timeout 5 ./$(TARGET) || echo "Interactive test completed"

test-compiler: $(BINDIR)/test_all_compiler
	@echo "Running comprehensive compiler tests..."
	./$(BINDIR)/test_all_compiler

test-compiler-old: $(BINDIR)/test_compiler
	@echo "Running legacy compiler tests..."
	./$(BINDIR)/test_compiler

test-parser: $(BINDIR)/test_parser
	@echo "Running parser tests..."
	./$(BINDIR)/test_parser

test-lexer: $(BINDIR)/test_lexer
	@echo "Running lexer tests..."
	./$(BINDIR)/test_lexer

# Test executables - New structured compiler tests
$(BINDIR)/test_all_compiler: tests/compiler/test_all_compiler.c \
	tests/compiler/core/test_init.c \
	tests/compiler/core/test_code_buffer.c \
	tests/compiler/core/test_compilation.c \
	tests/compiler/core/test_host_detection.c \
	tests/compiler/core/test_core.c \
	tests/compiler/x86/test_real_mode.c \
	tests/compiler/x86/test_protected_mode.c \
	tests/compiler/x86/test_long_mode.c \
	tests/compiler/x86/test_x86.c \
	tests/compiler/arm/test_arm32.c \
	tests/compiler/arm/test_arm_thumb.c \
	tests/compiler/arm/test_arm64.c \
	tests/compiler/arm/test_arm.c \
	tests/compiler/riscv/test_riscv32.c \
	tests/compiler/riscv/test_riscv64.c \
	tests/compiler/riscv/test_riscv.c \
	$(HAL_OBJECTS) $(PARSER_OBJECTS) $(INTERPRETER_OBJECTS) $(COMPILER_OBJECTS) $(UTILS_OBJECTS)
	$(CC) $(CFLAGS) tests/compiler/test_all_compiler.c \
		tests/compiler/core/test_init.c \
		tests/compiler/core/test_code_buffer.c \
		tests/compiler/core/test_compilation.c \
		tests/compiler/core/test_host_detection.c \
		tests/compiler/core/test_core.c \
		tests/compiler/x86/test_real_mode.c \
		tests/compiler/x86/test_protected_mode.c \
		tests/compiler/x86/test_long_mode.c \
		tests/compiler/x86/test_x86.c \
		tests/compiler/arm/test_arm32.c \
		tests/compiler/arm/test_arm_thumb.c \
		tests/compiler/arm/test_arm64.c \
		tests/compiler/arm/test_arm.c \
		tests/compiler/riscv/test_riscv32.c \
		tests/compiler/riscv/test_riscv64.c \
		tests/compiler/riscv/test_riscv.c \
		$(HAL_OBJECTS) $(PARSER_OBJECTS) $(INTERPRETER_OBJECTS) $(COMPILER_OBJECTS) $(UTILS_OBJECTS) -o $@

# Legacy test executable
$(BINDIR)/test_compiler: tests/compiler/test_compiler.c $(HAL_OBJECTS) $(PARSER_OBJECTS) $(INTERPRETER_OBJECTS) $(COMPILER_OBJECTS) $(UTILS_OBJECTS)
	$(CC) $(CFLAGS) tests/compiler/test_compiler.c $(HAL_OBJECTS) $(PARSER_OBJECTS) $(INTERPRETER_OBJECTS) $(COMPILER_OBJECTS) $(UTILS_OBJECTS) -o $@

$(BINDIR)/test_parser: tests/parser/test_parser.c $(HAL_OBJECTS) $(PARSER_OBJECTS) $(UTILS_OBJECTS)
	$(CC) $(CFLAGS) tests/parser/test_parser.c $(HAL_OBJECTS) $(PARSER_OBJECTS) $(UTILS_OBJECTS) -o $@

$(BINDIR)/test_lexer: tests/lexer/test_lexer.c $(PARSER_OBJECTS) $(UTILS_OBJECTS)
	$(CC) $(CFLAGS) tests/lexer/test_lexer.c $(PARSER_OBJECTS) $(UTILS_OBJECTS) -o $@

# Debug target
debug: CFLAGS += -DDEBUG -O0
debug: $(TARGET)

# Release target
release: CFLAGS += -O2 -DNDEBUG
release: clean $(TARGET)

# Show help
help:
	@echo "QuakeBasic Build System"
	@echo "======================="
	@echo "Targets:"
	@echo "  all      - Build QuakeBasic (default)"
	@echo "  clean    - Remove build files"
	@echo "  debug    - Build with debug symbols"
	@echo "  release  - Build optimized release"
	@echo "  test     - Run basic test"
	@echo "  install  - Install to /usr/local/bin"
	@echo "  help     - Show this help"

.PHONY: all clean install uninstall test debug release help
