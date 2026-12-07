# Compiler Design

Welcome to the Compiler Design project! This repository contains an incremental compiler built from scratch in C++ using `flex` and `bison`, tracking all four compilation phases from lexical analysis to MIPS assembly code generation.

## Project Phases

Each phase of the compiler has its own dedicated directory and documentation:

- [**Phase 1: Lexical Analyzer**](./phase1-lexer/README.md) — Built using `flex` in C++. Tokenizes a custom C-like source language into keywords, operators, literals, and formatted lexical errors.
- [**Phase 2: Syntax Analyzer (Parser)**](./phase2-parser/README.md) — Built using `bison` and `flex` in C++. Validates grammatical structure and builds the symbol table across C and object-oriented constructs.
- [**Phase 3: Intermediate Code Generator**](./phase3-icg/README.md) — Extends the Phase 1/2 frontend with an AST, semantic analysis, and a Three-Address Code (TAC) generator using backpatching.
- [**Phase 4: Code Generation**](./phase4-codegen/README.md) — Optimizes the Three-Address Code and generates **MIPS assembly** targeting the **MARS 4.5** simulator.
