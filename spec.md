# **QuakeBasic Specification**

## **1. Project Overview**

**QuakeBasic** is a complete BASIC language system:

* **Integrated Development Environment (IDE)** with editor and debugger
* **Interpreter** for on‑the‑fly execution
* **Native compiler** producing optimized machine code executables
* A consistent **Hardware Abstraction Layer (HAL)** for platform‑independent display, input, and system I/O
* Portability across desktop and embedded systems
* Extendable graphics subsystem via HAL

QuakeBasic is implemented in **ISO C99/C11** with modular subsystems including parser, interpreter, compiler backend, debugger, editor, and HAL drivers.

---

## **2. Goals and Requirements**

### **Primary Goals**

1. Provide QuickBASIC‑like language and IDE experience
2. Support both **text mode** and **graphics mode** execution
3. Include an **editor, interpreter, native compiler, and debugger**
4. Use **text‑based source files (.BAS)** exclusively (no legacy binary form)
5. HAL abstraction to support different display/input backends

### **Non‑Goals**

* Do not use or support GWBasic binary formats
* Do not embed proprietary MS QuickBASIC code
* Do not restrict to DOS; support modern OS environments

---

## **3. Language Specification**

### **3.1 Language Paradigm**

QuakeBasic follows **QuickBASIC 4.5 language syntax and semantics**:

* Structured BASIC with optional line numbers
* Procedures (`SUB...END SUB`) and functions (`FUNCTION...END FUNCTION`)
* Control structures: `IF...THEN/ELSE`, `SELECT CASE`, `FOR...NEXT`, `DO...LOOP`
* Data types:

  * Numeric: `INTEGER`, `LONG`, `SINGLE`, `DOUBLE`
  * String: `STRING`
  * User‑defined types (UDTs) via `TYPE...END TYPE`
* Arrays: static and dynamic
* File I/O, graphics, sound, and advanced built‑ins (where HAL/backends support)

### **3.2 Syntax Rules**

* Keywords are case‑insensitive
* Statements terminate at newline; multiple statements can be separated by `:`
* Optional line numbers for compatibility but not required
* Comments introduced by `'`

### **3.3 Example Program**

```basic
PRINT "Hello, QuakeBasic!"
FOR i = 1 TO 10
    PRINT "Count"; i
NEXT i

SCREEN 1 ' Switch to graphics mode
PSET (100,100)
```

---

## **4. Integrated IDE Design**

### **4.1 Editor**

QuakeBasic IDE opens in editor mode with:

* Full keyboard editing (line insert, delete, copy/paste)
* QuickBASIC‑style shortcuts:

  * `F2` – List program
  * `F5` – Run program
  * `F8` – Compile to EXE
  * `F4` – Save
  * `F1` – Help (context sensitive)
  * `F7` – Debug (step/continue)
  * `Ctrl+S` – Save current file
* Multiple buffers (optional)
* On‑line context help for keywords (similar to QuickBASIC) ([PCjs][1])

### **4.2 Debugger**

* Breakpoints by line/condition
* Step over/into
* Watch and inspect variables
* Call stack display
* Immediate execution of BASIC expressions

---

## **5. Execution Model**

### **5.1 Interpreter**

* Reads `.BAS` text source
* Performs rapid parse and execution
* Suitable for development and debugging

### **5.2 Compiler**

* Front end uses same parser as interpreter
* Backend generates **native machine code** for the host platform
* Optional intermediate representation (IR)
* Can link with static runtime library (math, I/O, graphics, HAL adapters)
* CLI tools:

  ```sh
  qbcompile input.bas -o output.exe
  qbcompile -debug input.bas -o output.exe
  ```
* Support for compiler switches and debug info similar to QuickBASIC’s BC.EXE options ([jeffpar.github.io][2])

---

## **6. Hardware Abstraction Layer (HAL)**

The HAL abstracts all platform‑specific display and input details, allowing multiple backend implementations.

### **6.1 HAL Goals**

* Provide consistent API for console and graphics
* Backend interchangeability at runtime
* Support platform‑specific enhancements

---

## **7. Display Drivers**

### **7.1 Console Driver**

**Purpose:** Text‑mode output, keyboard input.
**Default console backend:** ANSI Terminal (Linux, macOS, Windows)

**API:**

```c
// Console Driver Interface
void console_init(void);
void console_clear(void);
void console_write(const char *text);
int  console_get_key(void);
void console_shutdown(void);
void console_get_size(int *w, int *h);
void console_get_position(int *x, int *y);
void console_set_position(int x, int y);
void console_write_at(int x, int y, const char *text);
```

**Characteristics:**

* Line buffering
* Input handling (blocking and non‑blocking)
* ANSI backend: Cursor manipulation via ANSI codes

---

### **7.2 Graphics Driver**

**Purpose:** Graphics display in SCREEN modes, pixel and vector operations.

**Core Graphics HAL API:**

```c
typedef struct {
    int width;
    int height;
    int pitch;
    int bitdepth;
    int pixelformat; // e.g., RGB888, RGB565, indexed
} graph_meminfo_t;

void gfx_init(void);
void gfx_shutdown(void);

int  gfx_get_display_modes(graph_meminfo_t **modes);
// Returns number of modes and allocated array

int  gfx_set_display_mode(int mode_index);
// Sets current display mode

graph_meminfo_t gfx_getmeminfo(void);

int  gfx_region_lock(int x, int y, int w, int h, void **ptr, size_t *size);
void gfx_region_unlock(void);

void gfx_draw_pixel(int x, int y, uint32_t color);
void gfx_update(void); // Present buffer
```

**Notes:**

* Lock/unlock ensures safe access to pixel buffer
* Default implementation may use memory buffer and software renderer
* GPUs and native libraries can implement backends (SDL2, DirectX, OpenGL)

---

## **8. SCREEN and Graphics Mode**

### **8.1 SCREEN Keyword**

In QuakeBasic language:

```
SCREEN mode[, width, height, colors]
```

* Switches between console (mode 0) and graphics (mode > 0)
* Populates graphics memory via `gfx` driver

### **8.2 Graphics Operations**

Support basic graphics primitives:

* `PSET`, `LINE`, `CIRCLE`, `DRAW`, `PUT`, etc.
* Rely on HAL for display updates

---

## **9. File and I/O Backend**

Via HAL:

* File open/read/write (C stdio or OS APIs)
* Directory access
* Optional modules for sound, network, and binary I/O

---

## **10. Compiler and Linker Integration**

* Modular code generation (per procedure)
* Linker to merge compiled modules with runtime
* Support for multi‑file projects
* Optional static and dynamic libraries

---

## **11. Debugging Infrastructure**

* Source‑level debugging metadata
* Breakpoint management
* Watches and expression evaluation
* Debugger console integrated into IDE

---

## **12. Toolchain Summary**

| Component   | Function                                |
| ----------- | --------------------------------------- |
| Editor      | Edit and manage QuakeBasic source       |
| Interpreter | Run programs quickly during development |
| Compiler    | Translate to native executable          |
| Debugger    | Set breakpoints, step, watch variables  |
| HAL         | Abstract display and input drivers      |

---

## **13. Language Extensions (Optional)**

Beyond QuickBASIC compatibility:

* Multi‑threaded timers and events
* Unicode/UTF‑8 string support
* Module namespace system
* Enhanced graphics and window management

---

## **14. Implementation Notes**

* Use **recursive descent parser** or **ANTLR‑generated parser**
* Intermediate Representation (IR) for compiler backend
* Abstract syntax tree for interpreter and code generation
* Backend code generator for x86_64, ARM, or WASM

---

## **15. Compliance and Compatibility**

* Source is text‑only `.BAS` files
* Must support majority of QuickBASIC 4.5 statements and functions
* Optional language extensions should not conflict with legacy syntax ([PCjs][1])

---

## **16. Specification Summary**

**QuakeBasic** is a portable, extensible system that combines:

* **QuickBASIC‑style editor**
* **Interpreter**
* **Native compiler**
* **Debugger**
* **HAL with console and graphics drivers**

Designed for modern platforms while retaining the classic language and IDE experience of **QuickBASIC 4.5**. ([winworldpc.com][3])

---

If you want, I can convert this into **a formal requirements document** (with use cases, API definitions in IDL, workflow diagrams, and implementation roadmap).

[1]: https://www.pcjs.org/documents/books/mspl13/basic/qblang/?utm_source=chatgpt.com "MS QuickBASIC 4.5 Language Reference"
[2]: https://jeffpar.github.io/kbarchive/kb/043/Q43090/?utm_source=chatgpt.com "Q43090: BC.EXE Command-Line Options for QuickBASIC and ..."
[3]: https://winworldpc.com/product/quickbasic/45?utm_source=chatgpt.com "QuickBasic 4.5"

