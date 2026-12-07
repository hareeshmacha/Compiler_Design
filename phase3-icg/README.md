# Phase 3 — Intermediate Code Generator

Converts a program written in our C-like source language into
**Three Address Code (TAC)** and stores it in an IR file.

It is the third phase of our compiler and builds on the earlier ones: the
lexer from Phase 1 and the grammar from Phase 2 (flex + bison), extended with
a syntax tree and a code generator written in C++17.

```
  source.c
     │
     ▼
  preprocess      #include dropped, #define expanded
     │
     ▼
  lexer.l         characters → tokens                     (Phase 1)
     │
     ▼
  parser.y        tokens → syntax tree                    (Phase 2 grammar + tree actions)
     │
     ▼
  gen_*.cpp       syntax tree → three-address code        (backpatching)
     │
     ▼
  output/source.ir
```

---

## Contents

1. [Quick start](#quick-start)
2. [Example](#example)
3. [Output format](#output-format)
4. [Instruction set](#instruction-set)
5. [Features](#features)
6. [Error detection](#error-detection)
7. [How the translation works](#how-the-translation-works)
8. [Source files](#source-files)
9. [Tests](#tests)
10. [Limitations](#limitations)
11. [Corrections made for Phase 4](#corrections-made-for-phase-4)

---

## Quick start

Requirements: `g++` with C++17, `flex`, `bison`, `make`.
If `flex` / `bison` are not installed, `make` uses the parser and scanner
already generated from `parser.y` / `lexer.l` in `src/generated/`.
Works on Linux, macOS and Windows (MSYS2 / MinGW: `pacman -S make flex bison mingw-w64-ucrt-x86_64-gcc`).

```bash
make                           # build the generator  ->  ./icg
./icg test/test03_loops.c      # print the TAC and save it to output/test03_loops.ir
./run.sh ./icg                 # run every test in test/, results in test/output/
make clean                     # remove build files
```

Usage:

```
./icg <source.c> [output_dir]
```

- The IR is printed to the screen and saved to `output_dir/<source>.ir`
  (default `output/`).
- If the program has lexical, syntax or semantic errors, every error is
  reported with its line number, **no IR file is written**, and the exit code is 1.

---

## Example

Source:

```c
#define N 3
int main() {
    int s = 0;
    for (int i = 0; i < N; i++)
        if (i != 1 && s < 10)
            s += i;
    return s;
}
```

Generated IR (`./icg example.c`):

```
=== FUNCTION int main() ===
  symbol table:
    name          kind   type                  width  offset
    s             local  int                   4      0
    i             local  int                   4      4
    t1            temp   int                   4      8
    t2            temp   int                   4      12
    frame size: 16 bytes
  code:
     1:  s = 0
     2:  i = 0
     3:  if i < 3 goto 5          ← loop condition (N replaced by 3)
     4:  goto 14                  ← condition false: leave the loop
     5:  if i != 1 goto 7         ← first half of &&
     6:  goto 11                  ← false: skip the body (short-circuit)
     7:  if s < 10 goto 9         ← second half of &&
     8:  goto 11
     9:  t1 = s + i               ← s += i
    10:  s = t1
    11:  t2 = i + 1               ← i++
    12:  i = t2
    13:  goto 3                   ← back to the condition
    14:  return s
```

Array access uses byte offsets. For `int a[3][4]`, the statement
`a[i][j] = 7` becomes:

```
     3:  t1 = i * 16              ← one row = 4 ints = 16 bytes
     4:  t2 = j * 4
     5:  t3 = t1 + t2
     6:  a[t3] = 7
```

---

## Output format

Every `.ir` file has up to three sections:

| Section | Contents |
|---|---|
| `=== RECORD LAYOUTS ===` | every struct, union and class: size, alignment, and the offset of each field (with `public`/`private` for classes), plus its methods and constructors |
| `=== GLOBAL / STATIC DATA ===` | global variables and `static` locals with their type, width and initial value |
| `=== FUNCTION ... ===` | one per function: its **symbol table** (parameters, locals and temporaries with type, width and frame offset), then its **numbered instructions** |

Sizes are for a 32-bit target: `char` 1, `short` 2, `int` 4, `long` 4,
`long long` 8, `float` 4, `double` 8, pointers 4. Jump targets are instruction numbers,
filled in by backpatching.

Naming conventions:

| In the IR | Meaning |
|---|---|
| `t1, t2, ...` | temporaries |
| `x.1` | a variable `x` declared in an inner block, shadowing an outer `x` |
| `count.calls` | the `static` variable `calls` inside function `count` (a second `static calls` in another block of `count` is `count.calls.1`; in an overloaded function the IR name is used: `pick_i.calls`) |
| `Point.move` | method `move` of class `Point`; its first parameter is `this` |
| `Point.Point` | the (default) constructor of `Point` |
| `pick_i`, `pick_d`, `pick_pc` | overloaded functions `pick(int)`, `pick(double)`, `pick(char*)` |
| `<anon>` | an anonymous struct or union member (its fields are reached directly) |

---

## Instruction set

| Instruction | Meaning |
|---|---|
| `x = y` | copy (structs are copied whole) |
| `x = y op z` | binary operation: `+ - * / % & \| ^ << >>` |
| `x = - y` &nbsp; `x = ~ y` | unary minus, bitwise not |
| `x = (type) y` | type conversion, e.g. `(float) i`, `(int) d` |
| `goto n` | jump to instruction n |
| `if x relop y goto n` | conditional jump; relop is `< > <= >= == !=` |
| `x = a[i]` &nbsp; `a[i] = x` | load / store at byte offset `i` inside array or struct `a` |
| `x = &y` | address of `y` |
| `x = *p` &nbsp; `*p = x` | load / store through a pointer |
| `param x` | pass an argument (left to right) |
| `call f, n` &nbsp; `x = call f, n` | call `f` with `n` arguments |
| `return` &nbsp; `return x` | return from the function |
| `va_start ap, last` &nbsp; `x = va_arg ap, type` &nbsp; `va_end ap` | variable arguments |

---

## Features

### Expressions and statements

| Feature | Translation |
|---|---|
| Arithmetic `+ - * / %`, bitwise `& \| ^ ~ << >>`, unary `-` | one temporary per operation, correct precedence |
| Relational `< > <= >= == !=`, logical `&& \|\| !` | jumps with **short-circuit evaluation**; as values they produce 0 or 1 |
| Assignment `=` and all compound forms `+= -= *= /= %= &= \|= ^= <<= >>=` | load, operate, store; chains like `x = y = z = 5` |
| `++` / `--`, prefix and postfix | on variables, array elements, struct fields and `*p`; postfix yields the old value |
| Type conversions | automatic between `char`, `int`, `float` and `double`; explicit casts `(int) x` |
| `?:`, comma operator | jumps into one temporary; both sides of `,` evaluated |
| `sizeof(type)`, `sizeof expr` | computed at compile time; `sizeof(int) * n` and `sizeof(int) + 1` are arithmetic on the size, not a cast of `*n` or `+1` |
| `if`, `if-else`, else-if chains | backpatching of true / false / next lists |
| `while`, `do-while`, `for`, **`until`** | backpatching; `until (B) S` repeats `S` while `B` is false |
| `switch` / `case` / `default` | case tests placed after the body; fall-through kept; `case 'a':` and constant expressions allowed |
| `break`, `continue`, `goto` and labels | jumps patched when the loop, switch or function ends |

### Data

| Feature | Translation |
|---|---|
| `int`, `char`, `float`, `double`, `bool`, `short`, `long`, `long long` (64-bit), `signed` / `unsigned` forms | sizes and conversions as listed above; unsigned values wrap, and comparisons between signed and unsigned follow C (`-1 < 1u` is false) |
| Integer literals | type from suffix and size: `1u` unsigned, `10LL` long long, decimals too large for `int` become `long long` |
| 1-D and multi-dimensional arrays | byte offset `i * width`; constant indices folded |
| Initializers | `{1, 2, 3}`, nested `{{1, 2}, {3, 4}}`, `char s[] = "abc"`, `= {}`; everything not mentioned is set to 0 |
| Designated initializers | `{[4] = 9, [1] = 7}`, `{.y = 2, .x = 1}`, nested `.in.x = 3`; array size taken from the largest index |
| Brace elision | inner braces may be left out: `struct Line l = {1, 2, 3, 4};` fills `l.a` then `l.b` |
| Pointers, multi-level pointers (`**`, `***`) | `&`, `*`; arithmetic scaled by the element size; pointer difference divided by it |
| References (`int &r = x`, reference parameters) | stored as an address, dereferenced automatically; a `const T&` bound to a value gets a temporary |
| Functions returning references (`int &f()`) | return an address; `f(x) = 5;`, `f(x)++`, `f(a, b).field -= 1` |
| `c ? a : b` as an lvalue | `(x < y ? x : y) = 10;`, `int &r = c ? a : b;` |
| Structures, nested structures, arrays of structures | field offsets from the record layout; `.` and `->` |
| Anonymous struct / union members (C11) | `struct { int a; char b[4]; };` inside a struct: `s.a`, `s.b` reached directly |
| `a[i]` written as `i[a]` | the operands are swapped (`2[table]` is `table[2]`) |
| Unions, enums | union fields share offset 0; enum constants replaced by values |
| `typedef` | including `typedef struct {...} Name;` |
| `static` and global variables | in the data section; initial values may be constants, strings, `NULL` or addresses (`&x`) |
| `const` | assignments to `const` variables are reported |

### Functions

| Feature | Translation |
|---|---|
| Definitions, prototypes, recursion | `param` / `call`; argument count checked, arguments converted to parameter types |
| Function overloading | `pick(int)`, `pick(double)`, `pick(char*)`, `pick(int, int)`: each gets its own IR name, and a call chooses the best match (exact, then promotion, then conversion), so `pick('c')` calls `pick(int)` |
| Variable arguments (`...`) | `va_start` / `va_arg` / `va_end` instructions |
| Command-line input `main(int argc, char *argv[])` | normal parameters of `main` |
| `printf`, `scanf` | ordinary calls |
| Dynamic memory (`malloc`, `calloc`, `realloc`, `free`) | ordinary calls |
| C library functions (`strlen`, `strcpy`, `strcmp`, `strcat`, `abs`, `atoi`, `sqrt`, `pow`, `putchar`, `puts`, `memset`, `toupper`, ...) | calls with the library's return type, no declaration needed |

### Classes

| Feature | Translation |
|---|---|
| Fields with `public` / `private` / `protected` | laid out like a struct; access checked |
| Methods | `Class.method` with `this` as the first parameter; fields used without `this->` work too |
| Default constructor `Point() { ... }` | `Point.Point(this)`, called for every object declared (also each element of an array of objects) |
| Methods defined outside the class | `void Point::move(int dx) { ... }` |
| `const` methods, arrays of objects, objects passed to functions | supported |

### Preprocessor and literals

| Feature | Translation |
|---|---|
| `#include <...>` | dropped (library functions are built in) |
| `#define N 10`, `#define MAX(a, b) ...` | constant and function-like macros expanded |
| Strings and characters | escapes (`\n \t \\ \" \0`), adjacent strings joined (`"ab" "cd"`), multi-character constants like `'ab'` (warning, as in gcc) |

---

## Error detection

Errors are reported with line numbers, and no IR is generated.

| Kind | Examples |
|---|---|
| Lexical | illegal characters, unterminated strings and comments, invalid escapes |
| Syntax | missing `;`, unbalanced brackets, malformed expressions |
| Names | undeclared variables and functions, redeclaration in the same scope, unknown struct members, undefined `goto` labels |
| Types | `char *s = 5;`, `int x = ptr;`, struct assigned from another type, assignment to an array, wrong argument types |
| Functions | wrong number of arguments, `return;` in a non-`void` function, returning a value from a `void` function, calling something that is not a function |
| Statements | `break` / `continue` outside a loop, duplicate `case` values |
| Classes | private member access from outside the class, missing constructor |
| Other | assignment to a `const` variable, `++` on a non-variable (`a+++++b`) |

## How the translation works

The generator follows the syntax-directed translation scheme with
**backpatching** (Dragon Book, sections 6.6–6.7).

- An expression returns the **place** holding its value: a variable, a
  temporary or a constant.
- A boolean expression used in control flow returns two lists of jumps whose
  targets are not yet known: `truelist` (taken when true) and `falselist`.
- A statement returns a `nextlist`: jumps to whatever comes after it.
- `backpatch(list, n)` fills in target `n` for every jump in the list, once
  `n` is known.

| Construct | Rule |
|---|---|
| `a < b` | emit `if a < b goto _` (→ truelist) and `goto _` (→ falselist) |
| `B1 && B2` | backpatch(B1.true, start of B2); true = B2.true; false = B1.false + B2.false |
| `B1 \|\| B2` | backpatch(B1.false, start of B2); true = B1.true + B2.true; false = B2.false |
| `!B` | swap the true and false lists |
| `if (B) S1` | backpatch(B.true, start of S1); next = B.false + S1.next |
| `if (B) S1 else S2` | backpatch(B.true, S1); backpatch(B.false, S2); next = S1.next + `goto` after S1 + S2.next |
| `while (B) S1` | backpatch(B.true, S1); backpatch(S1.next, start of B); emit `goto` start of B; next = B.false |
| `until (B) S1` | like `while`, with the true and false lists swapped |
| `do S1 while (B)` | backpatch(B.true, start of S1); next = B.false |
| `for (I; B; U) S1` | I, then like `while`, with S1.next and `continue` going to U |
| `switch (E) { ... }` | `t = E; goto tests;` body; `tests: if t == v1 goto L1 ...`; `break` → next |
| statement list `L S` | backpatch(L.next, start of S) |

The generator makes two passes over the tree. The first records every
type, global variable and function signature, so functions can be called
before they are defined. The second generates each function's code.

---

## Source files

### Driver and front end

| File | Role |
|---|---|
| `src/main.cpp` | runs the phases in order: preprocess → parse → generate → write `output/<name>.ir` |
| `src/preprocess.cpp` | drops `#include`, expands `#define` constants and macros, keeps line numbers |
| `src/lexer.l` | flex scanner (from Phase 1): tokens and lexical errors; returns `TYPE_NAME` for struct, class and typedef names |
| `src/parser.y` | bison grammar (from Phase 2): checks syntax and builds the syntax tree |
| `src/ast.cpp` | creates syntax tree nodes |
| `src/symbol_table.cpp` | scoped table telling the lexer which names are types |
| `src/error_handler.cpp` | prints lexical errors and warnings |

### Code generator

| File | Role |
|---|---|
| `src/gen_func.cpp` | entry point `generateIR()`: the two passes, function bodies, writing the IR file |
| `src/gen_stmt.cpp` | statements with backpatching: `if`, loops, `switch`, `break`, `continue`, `goto`, `return` |
| `src/gen_expr.cpp` | expressions, function and method calls, boolean expressions as jumps (`genCond`) |
| `src/gen_lvalue.cpp` | arithmetic, type conversions, and addresses of array elements, struct fields and pointer targets |
| `src/gen_decl.cpp` | declarations, `static`, `typedef`, constructor calls |
| `src/gen_init.cpp` | initializers: positional, designated, brace elision, strings, zero-filling |
| `src/gen_types.cpp` | types from declarations, struct / union / class layouts, enums, constant expressions |
| `src/gen_symbols.cpp` | scopes, symbol tables with frame offsets, temporaries, error collection |
| `src/tac.cpp` | instruction storage: `emit`, `makelist`, `merge`, `backpatch`, printing |
| `src/types.cpp` | type sizes, alignment and names |

### Headers (`include/`)

| File | Declares |
|---|---|
| `ast.hpp` | the syntax tree node |
| `tac.hpp` | quadruples and backpatching |
| `types.hpp` | types and record layouts |
| `gen.hpp` | everything shared by the `gen_*.cpp` files |
| `icg.hpp` | `generateIR()` |
| `preprocess.hpp` | `preprocess()` |
| `symbol_table.hpp`, `error_handler.hpp`, `semantic_types.hpp` | front-end helpers from Phase 2 |

### Build and tests

| File | Role |
|---|---|
| `makefile` | runs bison and flex, compiles everything into `obj/`, links `icg` |
| `run.sh` | runs `icg` on every test, saves results in `test/output/`, compares them with `test/expected/` |
| `test/*.c` | the test programs |
| `test/expected/` | correct output: `.ir` for valid programs, `.err` for the error tests |
| `test/output/` | output of the last `./run.sh` |

---

## Tests

```bash
./run.sh ./icg
```

| Test | Covers |
|---|---|
| `test01_expressions.c` | all operators, compound assignment, `++`/`--`, casts, `?:` |
| `test02_if_else.c` | `if`, `if-else`, else-if, nesting, short-circuit conditions |
| `test03_loops.c` | `while`, `do-while`, `for`, `until`, nested loops, `break`, `continue` |
| `test04_switch_goto.c` | `switch` with fall-through and `default`, `goto` |
| `test05_arrays.c` | `int` / `char` arrays, 1-D to 3-D, initializers, `#include` / `#define`, joined strings |
| `test06_functions.c` | prototypes, recursion, nested calls, `static` locals, macros, library functions, `printf`, `scanf` |
| `test07_pointers_refs.c` | pointers, 3-level pointers, pointer arithmetic, references |
| `test08_structs_typedef.c` | structs, nested structs, arrays of structs, `->`, union, enum, `typedef`, global pointer initializers |
| `test09_memory_varargs_args.c` | `malloc` / `calloc` / `realloc` / `free`, varargs, `argc` / `argv` |
| `test10_classes.c` | classes, access control, methods (also defined outside the class with `::`), `this`, `const` methods, default constructors, objects and arrays of objects passed to functions |
| `test11_syntax_error.c` | syntax errors reported, no IR |
| `test12_semantic_errors.c` | every semantic error listed under [Error detection](#error-detection) |
| `test13_tricky_cases.c` | value of `x++`, `++` on elements / fields / `*p`, `sizeof(type)` and `sizeof(int) * n`, loop and block scopes, `case 'a'`, comma operator, escapes, global strings, floats |
| `test14_c_features.c` | `long long`, unsigned wrap-around and comparisons, literal suffixes, designated initializers, brace elision, anonymous members, `= {}`, `i[a]`, function overloading, functions returning references |

Expected output (`./run.sh ./icg`):

```
[PASS] test01_expressions               IR -> test/output/test01_expressions.ir
...
[PASS] test11_syntax_error              errors reported, no IR generated
[PASS] test12_semantic_errors           errors reported, no IR generated
[PASS] test13_tricky_cases              IR -> test/output/test13_tricky_cases.ir
[PASS] test14_c_features                IR -> test/output/test14_c_features.ir
======================================================
Tests passed: 14
Tests failed: 0
```

---

## Limitations

- A class has at most one constructor, the default one, defined inside the
  class.
- The preprocessor handles `#include` and `#define`. Other directives such as
  `#if` / `#ifdef` are dropped, so the code in both branches is kept.
- Arguments are evaluated left to right. C leaves the order unspecified, so
  `f(i++, i++)` may differ from another compiler.

---

## Corrections made for Phase 4

While building the code generator (Phase 4) the IR was checked again, and
these mistakes were corrected. All 14 tests still pass; the expected IR of
`test10`, `test13` and `test14` changed as described.

| # | Problem | Correction |
|---|---|---|
| 1 | Two `static` locals with the same name (in two blocks of one function, or in two overloads such as `g(int)` / `g(double)`) got the same IR name (`f.k`, `g.s`) and therefore shared one variable, even with different types | each gets its own name: `f.k`, `f.k.1`, `g_i.s`, `g_d.s` |
| 2 | A comparison of two constants lost its signedness: `-1 < 1u` became `if 4294967295 < 1 goto`, which a machine compares as signed (wrong answer) | comparisons of constants are decided at compile time and become a plain `goto` |
| 3 | Constants in `param`, `if`, `return` and stores had no type, so `param 2.5` (float or double?) or `p[4] = 0` (1, 2 or 4 bytes?) could not be translated | every instruction also records the type it works on (`Quad::ty`, not printed, so the IR text is unchanged) |
| 4 | `sizeof expr` discarded its code but kept its temporaries in the symbol table (unused frame space, gaps in the numbering) | the temporaries are discarded too |
| 5 | Global initial values were kept only as text; a union showed `{1.5f}` without saying which member, and float suffixes stayed in | each global also keeps its value scalar by scalar (offset, type, value) for the data section; unions print the member (`{.f = 1.5}`) |
| 6 | `bool b = 5;` stored 5, and `bool ok = ptr;` stored the address | conversion to `bool` gives 0 or 1 (`t = (bool) x`) |
| 7 | `\x41` and `\101` escapes inside strings were split into several characters | decoded as one character |
| 8 | Math functions without a prototype received integer arguments as integers: `pow(2, 10)` passed two ints | `sqrt pow fabs floor ceil sin cos exp log` take `double`, `abs toupper isdigit ...` take `int`, as declared in `<math.h>` / `<ctype.h>` |
| 9 | A method could not be called on a temporary object: `p.twice().get()` was "not assignable" | the object is kept in a temporary and its address passed as `this` |
| 10 | `int x; ... int x = 5;` at file level made two variables | one variable with the later initial value |
| 11 | Constant integer arithmetic was left to run time (`t1 = 20 / 4`) | folded: `5` |
| 12 | A method's header printed `Account* this`, its symbol table `class Account*` | both print `class Account*` |
| 13 | `int printf(char *, ...);` (a prototype of a library function) and a `;` after a method body inside a class were syntax errors | accepted |
| 14 | A union without a name (`typedef union { ... } Word;`, `struct V { union { int i; float f; } as; };`) was a syntax error | accepted, like a struct without a name |
| 15 | Objects inside an object (`class Line { Point a, b; }`) and global objects were never constructed | member objects are constructed before the class's own constructor; global objects at the start of `main` |
| 16 | A global initialised with the address of an element or field (`int *p = &grid[2][3];`, `&rec.b[1]`, `arr + 2`) was rejected | accepted: the IR records `&grid+44` |
