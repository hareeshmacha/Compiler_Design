# Compiler Design — C-Like Language Compiler

An end-to-end, multi-phase compiler built from scratch in **C++17** using **Flex** and **Bison**. It translates a custom C-like source language (with structs, pointers, dynamic memory, classes, and custom control flow) through lexical analysis, syntax/semantic analysis, three-address intermediate code generation, optimization, and **MIPS32 assembly** targeting the **MARS 4.5** simulator.

---

## Compilation Pipeline

```text
  source.c
     │
     ▼
  [Phase 1] Lexical Analyzer (flex)           ──► Token stream & lexical error report
     │
     ▼
  [Phase 2] Syntax Analyzer (bison + flex)    ──► Parse validation & scoped symbol table
     │
     ▼
  [Phase 3] Intermediate Code Generator       ──► AST, semantic checks & Three-Address Code (.ir)
     │
     ▼
  [Phase 4] Optimizer & MIPS Code Generator   ──► Optimized TAC + MIPS32 assembly (.asm)
     │
     ▼
  MARS 4.5 Simulator                          ──► Program execution
```

---

## Project Phases

| Phase | Directory | Executable | Description | Documentation |
| :--- | :--- | :--- | :--- | :--- |
| **Phase 1** | `phase1-lexer/` | `./lexer` | Flex-based scanner with `O(1)` keyword lookup and structured error reporting | [Phase 1 README](./phase1-lexer/README.md) |
| **Phase 2** | `phase2-parser/` | `./syntax_analyzer` | Bison LALR(1) grammar, operator precedence, and scoped symbol table | [Phase 2 README](./phase2-parser/README.md) |
| **Phase 3** | `phase3-icg/` | `./icg` | Preprocessor, AST construction, type/semantic checking, and TAC emission with backpatching | [Phase 3 README](./phase3-icg/README.md) |
| **Phase 4** | `phase4-codegen/` | `./compiler` | TAC optimization, register allocation, peephole passes, and MIPS32 codegen for MARS 4.5 | [Phase 4 README](./phase4-codegen/README.md) |

---

## Language Features

- **Core Types & Operators:** `int`, `char`, `float`, `double`, `void`, `short`, `long`, `signed`, `unsigned`, `bool`, `static`, arithmetic, relational, logical, bitwise, shift, compound assignment (`+=`, `<<=`, ...), and ternary (`?:`) operators.
- **Control Flow:** `if` / `else`, `for`, `while`, `do-while`, `until` (inverse `while` loop), `switch` / `case` / `default`, `break`, `continue`, `goto`, and `return`.
- **Functions & Recursion:** Prototypes, pass-by-value and pass-by-reference, variadic arguments (`...`), and recursion.
- **Pointers, Arrays & Memory:** Multi-level pointers, pointer arithmetic, references (`&`), multi-dimensional arrays, `sizeof`, `malloc`, `calloc`, and `free`.
- **User-Defined Types & OOP:** `struct`, `union`, `enum`, `typedef`, `class` with `public` / `private` / `protected` access specifiers, `this`, scope resolution (`::`), and member access (`.` / `->`).
- **Preprocessor & I/O:** `#define` macro expansion, `#include` handling, `printf`, and `scanf`.

---

## Quick Start

### Prerequisites
- `g++` (C++17 or newer) and `make`
- `flex` and `bison` *(optional for Phases 3 & 4 — pre-generated parser/lexer fallbacks are included under `src/generated/`)*
- **Java 8+** and **MARS 4.5** (`Mars4_5.jar`) *(required only to execute Phase 4 `.asm` outputs)*

### Build & Run Tests

Each phase is self-contained with its own `makefile` and `run.sh` test runner:

```bash
# Phase 1: Lexical Analyzer
cd phase1-lexer && make && ./run.sh ./lexer

# Phase 2: Syntax Analyzer
cd phase2-parser && make && ./run.sh ./syntax_analyzer

# Phase 3: Intermediate Code Generator
cd phase3-icg && make && ./run.sh ./icg

# Phase 4: Optimizer & MIPS Code Generator
cd phase4-codegen && make && ./run.sh ./compiler
```

To compile a single source file with the final compiler:

```bash
cd phase4-codegen
make
./compiler test/test06_functions.c        # emits output/test06_functions.ir & .asm
java -jar Mars4_5.jar nc output/test06_functions.asm
```

---

## Repository Structure

```text
Compiler_Design/
├── phase1-lexer/          # Lexical analyzer (Flex + C++17)
├── phase2-parser/         # Syntax analyzer & symbol table (Bison + Flex)
├── phase3-icg/            # AST, semantic analysis & Three-Address Code generator
├── phase4-codegen/        # TAC optimizer, MIPS32 backend & runtime library
├── .gitignore
└── README.md
```
