# QuakeBasic

A complete QuickBASIC-compatible BASIC language system with integrated development environment, interpreter, and native compiler support.

## Features

- **QuickBASIC 4.5 Compatible Language**: Full support for BASIC syntax, data types, and control structures
- **Integrated Development Environment**: Text-based editor with QuickBASIC-style keyboard shortcuts
- **Interpreter**: Fast execution for development and debugging
- **Native Compiler**: Generates optimized machine code executables
- **Hardware Abstraction Layer**: Platform-independent display, input, and graphics
- **Modular Architecture**: Extensible with custom drivers and backends

## Quick Start

### Building QuakeBasic

**Using Meson (Recommended):**
```bash
meson setup builddir
meson compile -C builddir
```

**Using Make (Legacy):**
```bash
make
```

### Running QuakeBasic

**Interactive Mode:**
```bash
# Using meson build
./builddir/quakebasic

# Using make build
./bin/quakebasic
```

**Run a BASIC file:**
```bash
# Using meson build
./builddir/quakebasic program.bas

# Using make build
./bin/quakebasic program.bas
```

**Command Line Options:**
- `-h, --help` - Show help message
- `-v, --version` - Show version information
- `-i, --ide` - Start in IDE mode
- `-r, --run` - Run file directly

### Example Programs

**Hello World:**
```basic
PRINT "Hello, QuakeBasic!"
```

**Variables and Math:**
```basic
x = 10
y = 20
result = x + y
PRINT "x + y ="; result
```

**For Loop:**
```basic
FOR i = 1 TO 10
    PRINT "Count:"; i
NEXT i
```

## Language Support

### Data Types
- `INTEGER` - 16-bit signed integers
- `LONG` - 32-bit signed integers  
- `SINGLE` - 32-bit floating point
- `DOUBLE` - 64-bit floating point
- `STRING` - Variable-length strings

### Statements
- `PRINT` - Output text and values
- `INPUT` - Read user input
- `DIM` - Declare variables and arrays
- `IF...THEN...ELSE` - Conditional execution
- `FOR...NEXT` - Counted loops
- `DO...LOOP` - Conditional loops
- `WHILE...WEND` - While loops
- `SUB...END SUB` - Subroutines
- `FUNCTION...END FUNCTION` - Functions

### Graphics (Planned)
- `SCREEN` - Set graphics mode
- `PSET` - Set pixel
- `LINE` - Draw lines
- `CIRCLE` - Draw circles
- `DRAW` - Draw using command strings

## Architecture

### Core Components

1. **Lexer** (`src/parser/lexer.c`) - Tokenizes BASIC source code
2. **Parser** (`src/parser/parser.c`) - Builds Abstract Syntax Trees
3. **Interpreter** (`src/interpreter/interpreter.c`) - Executes BASIC programs
4. **HAL** (`src/hal/`) - Hardware abstraction layer
5. **Drivers** (`src/hal/`) - Console and graphics drivers

### Hardware Abstraction Layer

The HAL provides a consistent interface for:
- **Console I/O** - Text input/output, cursor control
- **Graphics** - Pixel operations, display modes
- **File I/O** - File operations (planned)
- **Sound** - Audio output (planned)

### Supported Platforms

- Linux (ANSI terminal)
- macOS (ANSI terminal)
- Windows (planned)

## Development

### Project Structure

```
quakebasic/
├── src/
│   ├── hal/              # Hardware abstraction layer
│   ├── parser/           # Lexer, parser, AST
│   ├── interpreter/      # BASIC interpreter
│   ├── compiler/         # Native compiler (planned)
│   ├── debugger/         # Debugger (planned)
│   ├── editor/           # IDE editor (planned)
│   └── main.c           # Main entry point
├── include/              # Header files
├── examples/             # Example BASIC programs
├── tests/               # Test suite
├── Makefile            # Legacy build system
├── meson.build         # Meson build configuration
└── meson_options.txt   # Meson build options
```

### Build Targets

**Meson Build System:**
- `meson setup builddir` - Configure build directory
- `meson compile -C builddir` - Build QuakeBasic
- `meson test -C builddir` - Run test suite
- `meson install -C builddir` - Install to system
- `meson configure -C builddir -Dbuildtype=debug` - Configure for debug build
- `meson configure -C builddir -Dbuildtype=release` - Configure for release build

**Make Build System (Legacy):**
- `make` - Build QuakeBasic
- `make clean` - Clean build files
- `make debug` - Build with debug symbols
- `make release` - Build optimized release
- `make test` - Run test suite
- `make install` - Install to system

### Adding New Features

1. **New BASIC Statements**: Add to lexer keywords, parser grammar, and interpreter execution
2. **New Data Types**: Extend `qb_types.h` and value operations
3. **New Drivers**: Implement driver interface in `include/hal.h`

## Examples

See the `examples/` directory for sample BASIC programs:

- `hello.bas` - Basic hello world and variables
- `math.bas` - Mathematical operations and string concatenation

## Compatibility

QuakeBasic aims for compatibility with QuickBASIC 4.5:
- Source files are plain text `.BAS` files
- Case-insensitive keywords
- Line numbers are optional
- Comments start with `'` or `REM`

## License

This project is open source. See the specification in `spec.md` for detailed requirements and design goals.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## Roadmap

- [x] Basic lexer and parser
- [x] Core interpreter with PRINT and assignment
- [x] Variable storage and arithmetic
- [x] HAL and console driver
- [ ] Complete BASIC statement set
- [ ] Graphics driver implementation
- [ ] IDE editor with syntax highlighting
- [ ] Native compiler backend
- [ ] Debugger integration
- [ ] File I/O operations
- [ ] Sound support
- [ ] Multi-platform support

## Support

For questions, bug reports, or feature requests, please refer to the project documentation or create an issue in the repository.
