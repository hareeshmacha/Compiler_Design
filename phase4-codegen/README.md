# Phase 4 — Code Generation

The last phase of our compiler. It reads a program in our C-like language,
turns it into three-address code (Phase 3), optimises it, and writes
**MIPS assembly** that runs on the **MARS 4.5** simulator.

```bash
make                                         # build ./compiler
./compiler test/test06_functions.c           # -> output/test06_functions.asm
java -jar Mars4_5.jar nc output/test06_functions.asm
./run.sh ./compiler                          # run every test in test/
```

---

## Simulator

**MARS 4.5** (`Mars4_5.jar`, needs Java 8+).

- Install Java on WSL / Ubuntu: `sudo apt install default-jre`
- Download `Mars4_5.jar` from https://github.com/dpetersanderson/MARS/releases
  and put it in this folder (or its parent folder, or set `MARS_JAR=/path/to/Mars4_5.jar`).
- Run a program: `java -jar Mars4_5.jar nc file.asm`
  (`nc` hides the banner; add `pa arg1 arg2 ...` to pass command-line arguments).
- Or open the `.asm` in the MARS window, press **F3** (assemble) and **F5** (run).

---

## Building

```bash
sudo apt install build-essential flex bison     # once
make                                            # builds ./compiler
make clean                                      # removes build files and outputs
```

If `flex` / `bison` are missing, `make` uses the ready-made scanner and
parser in `src/generated/`.

```
./compiler [-O0 | -O1] <source.c> [output_dir]
```

| Option | Meaning |
|---|---|
| `-O1` (default) | optimise the TAC and the MIPS |
| `-O0` | no optimisation |

Output files (in `output/` by default):

| File | Contents |
|---|---|
| `name.asm` | the MIPS program |
| `name.ir` | three-address code from Phase 3 |
| `name.opt.ir` | three-address code after optimisation |

If the source has errors, they are printed with line numbers and no `.asm` is written.

---

## Files

| File | Job |
|---|---|
| `src/main.cpp` | runs all the phases and writes the output files |
| `src/mips_gen.cpp` | start of code generation: startup code, order of the output |
| `src/mips_frame.cpp` | stack frames, where each variable lives, loads and stores, type conversions |
| `src/mips_instr.cpp` | translates each TAC instruction |
| `src/mips_call.cpp` | function calls, returns, prologue / epilogue, variable arguments |
| `src/mips_data.cpp` | `.data` section: globals, statics, strings, float constants |
| `src/mips_runtime.cpp` | `printf`, `scanf`, `malloc`, string and math functions written in MIPS |
| `src/optimize.cpp` | optimisations on the TAC |
| `src/peephole.cpp` | peephole optimisations on the MIPS |
| `src/lexer.l`, `src/parser.y`, `src/gen_*.cpp`, ... | front end from Phases 1–3 |
| `makefile`, `run.sh` | build and test |
| `test/` | test programs and their expected output (`test/expected/`) |

Functions longer than 30 lines have a comment above them.

---

## What it supports

- **Types:** `char`, `short`, `int`, `long`, `long long`, `unsigned`, `float`, `double`, `bool`
- **Operators:** arithmetic, bitwise, relational, logical (short-circuit), compound assignment, `++` / `--`, `?:`, comma, casts, `sizeof`
- **Statements:** `if` / `else`, `while`, `do-while`, `for`, `until`, `switch`, `break`, `continue`, `goto`
- **Data:** 1-D and multi-dimensional arrays, strings, pointers (also `int **`), references, structs, unions, enums, `typedef`, globals and `static` locals
- **Functions:** any parameter / return type (structs by value too), recursion, variable arguments (`...`), overloading
- **Classes:** fields, methods, `public` / `private` / `protected`, `this`, default constructor, methods defined outside the class
- **Library:** `printf`, `scanf`, `sprintf`, `sscanf`, `puts`, `putchar`, `getchar`, `malloc`, `calloc`, `realloc`, `free`, string functions, math functions
- **Command line:** `main(int argc, char *argv[])`

---

## How it works

**1. One TAC instruction at a time.** The generator walks the TAC from
Phase 3 and writes a small block of MIPS for each instruction, with the
instruction itself as a comment above it, so the `.asm` can be read side by
side with the `.ir`.

**2. Load → operate → store.** Every variable and temporary has a fixed
place in memory. An instruction like `t3 = a + b` loads `a` and `b` into
registers, adds them, and stores the result into `t3`'s slot. No register
allocation is needed, which keeps the generator simple.

**3. Where things live.**
Locals and temporaries are in the function's stack frame (`offset($fp)`).
Globals and `static` variables are labels in `.data` (`g_name`).
Strings and float constants are also in `.data` (`str_1`, `dbl_1`, ...).
`malloc` memory comes from the MARS heap (`sbrk`).

**4. Stack frame.**

```
    | argument n        |   pushed by the caller
    | ...               |
    | argument 1        |   <- $fp + frame size
    |-------------------|
    | locals and temps  |   <- $fp + 8 ...
    | saved $fp         |   <- $fp + 4
    | saved $ra         |   <- $fp + 0
```

**5. Calls.** The caller stores the arguments on the stack from left to
right and calls with `jal`. The result comes back in `$v0` (integers,
pointers), `$v0`/`$v1` (`long long`) or `$f0` (`float`, `double`). A method
gets the object's address (`this`) as a hidden first argument. Since all
arguments sit next to each other on the stack, `va_arg` just walks along them.

**6. Registers.** `$t0`, `$t2` hold the operands and `$t4` the result
(`$t1`/`$t3`/`$t5` are the high halves of a `long long`); `$t7`–`$t9` hold
addresses; `$f0`, `$f2`, `$f4` are used for `float` / `double`.

**7. Library.** `printf`, `scanf`, `malloc` and the rest are written in
MIPS inside `src/mips_runtime.cpp`. Only the functions the program uses
are added to its `.asm`.

**8. Startup.** The program starts at a small stub that builds `argc` /
`argv`, calls `main`, and exits with `main`'s return value.

### Example

```c
int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }
```

```
f_gcd:
	addiu $sp, $sp, -16         # frame: 16 bytes
	sw   $ra, 0($sp)            # save return address
	sw   $fp, 4($sp)            # save caller's frame pointer
	move $fp, $sp
					# 1: if b != 0 goto 4
	lw   $t0, 20($fp)
	bne  $t0, $zero, f_gcd_L4
					# 2: t1 = a
	lw   $t0, 16($fp)
	sw   $t0, 8($fp)
					# 3: goto 8
	j    f_gcd_L8
f_gcd_L4:
					# 4: t2 = a % b
	lw   $t0, 16($fp)
	lw   $t2, 20($fp)
	div  $t0, $t2
	mfhi $t4                    # remainder
	sw   $t4, 12($fp)
					# 7: t1 = call gcd, 2
	addiu $sp, $sp, -8          # 2 argument(s)
	move $t0, $t2
	sw   $t0, 0($sp)            # argument 1: b
	lw   $t0, 12($fp)
	sw   $t0, 4($sp)            # argument 2: t2
	jal  f_gcd
	addiu $sp, $sp, 8           # remove the arguments
	move $t0, $v0               # result
	sw   $t0, 8($fp)
f_gcd_L8:
					# 8: return t1
	lw   $t0, 8($fp)
	move $v0, $t0               # return value
f_gcd_ret:
	move $sp, $fp
	lw   $ra, 0($sp)
	lw   $fp, 4($sp)
	addiu $sp, $sp, 16          # pop the frame
	jr   $ra
```

---

## Optimisations

On by default (`-O1`). `run.sh` runs every test with and without them and
checks that the output is the same.

**On the TAC** (`src/optimize.cpp`):

| Optimisation | Before | After |
|---|---|---|
| Constant folding | `t1 = 4 * 8` | `t1 = 32` |
| Constant propagation | `w = 4` ; `t1 = w * 8` | `t1 = 32` |
| Copy propagation | `y = x` ; `t1 = y + 1` | `t1 = x + 1` |
| Algebraic simplification | `x + 0`, `x * 1`, `x * 0` | `x`, `x`, `0` |
| Strength reduction | `i * 4` | `i << 2` |
| Dead code elimination | unused values, unreachable code | removed |
| Jump optimisations | `goto` to a `goto`, `goto` to the next line | shortened / removed |

Values are only propagated for simple variables whose address is never
taken, so a pointer or a function call can't change them behind the
optimiser's back (`test14_opt_safety.c` checks this).

**On the MIPS** (`src/peephole.cpp`):

| Optimisation | Before | After |
|---|---|---|
| Redundant load | `sw $t4, 12($fp)` ; `lw $t0, 12($fp)` | `move $t0, $t4` |
| Immediate operand | `li $t2, 1` ; `subu $t4, $t0, $t2` | `addiu $t4, $t0, -1` |
| Compare with zero | `li $t2, 0` ; `beq $t0, $t2, L` | `beq $t0, $zero, L` |
| Useless jump / move | `j L` right before `L:`, `move $t0, $t0` | removed |

**Effect** (TAC instructions, and MIPS instructions executed in MARS):

| Test | TAC | executed `-O0` → `-O1` |
|---|---|---|
| test01_arith_logic | 249 → 86 | 18258 → 17901 |
| test06_functions | 225 → 208 | 717536 → 628890 (−12%) |
| test13_optimizations | 162 → 105 | 54030 → 44965 (−17%) |

---

## Tests

```bash
./run.sh ./compiler
```

For each `test/*.c`, `run.sh` compiles it (with `-O1` and `-O0`), runs it on
MARS, and compares the output with `test/expected/`. A `.in` file next to a
test is fed as keyboard input and a `.args` file as command-line arguments.

| Test | Checks |
|---|---|
| test01_arith_logic | operators, casts, `?:`, short-circuit |
| test02_control_flow | if / else, loops, `until`, switch, break, continue, goto |
| test03_arrays_strings | 1-D to 3-D arrays, strings, string functions |
| test04_pointers_refs | pointers, `int **`, references |
| test05_structs_unions | structs, unions, enums, typedef |
| test06_functions | recursion, variable arguments, overloading, static locals |
| test07_numbers | float, double, long long, math functions, printf formats |
| test08_classes | classes, methods, constructors, arrays of objects |
| test09_memory_args | malloc / free, linked list, argc / argv |
| test10_input | scanf |
| test11_syntax_error | syntax errors are reported |
| test12_semantic_errors | semantic errors are reported |
| test13_optimizations | code the optimiser improves |
| test14_opt_safety | cases where a careless optimiser would be wrong |
| test15_globals_members | global pointers to elements, objects inside objects, global objects, unnamed unions |
| given_* | test cases given with the assignment |

Expected outputs were checked against the same programs compiled with `g++`.

```
[PASS] test01_arith_logic         output matches | TAC 249 -> 86   | executed   18258 ->   17901
...
Tests passed: 22
Tests failed: 0
```

---

## Limitations

- `free` does not give memory back (the heap only grows).
- `long` is 32 bits; `long long` is 64 bits.
- MARS stops the program at the end of input, so `scanf` never returns `EOF`.
- `rand()` gives different numbers from glibc.
