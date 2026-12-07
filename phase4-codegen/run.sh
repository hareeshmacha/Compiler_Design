#!/bin/bash
# Runs the compiler over every test case in test/ and runs the generated
# MIPS assembly on the MARS 4.5 simulator.
#
#   ./run.sh ./compiler
#
# For each test/<name>.c:
#   * test/output/<name>.asm and <name>.ir are generated;
#   * the program is run with MARS (input from test/<name>.in if it exists,
#     program arguments from test/<name>.args if it exists) and what it prints
#     is saved in test/output/<name>.out;
#   * the result is compared with test/expected/<name>.out, or, for programs
#     with errors, the messages with test/expected/<name>.err;
#   * the program is also compiled without optimisation (-O0) into
#     test/output/O0/ and must print exactly the same; the number of MIPS
#     instructions executed with and without optimisation is shown.
#
# MARS is found in $MARS_JAR, or as Mars4_5.jar / Mars.jar in this folder or
# its parent. Without MARS the assembly is still generated (not run).

EXEC="${1:-./compiler}"
if [ ! -x "$EXEC" ]; then
    echo "Executable '$EXEC' not found. Build it first with: make"
    echo "Usage: ./run.sh <executable_path>"
    exit 1
fi
EXEC="$(cd "$(dirname "$EXEC")" && pwd)/$(basename "$EXEC")"

JAR="${MARS_JAR:-}"
for j in Mars4_5.jar Mars.jar ../Mars4_5.jar ../Mars.jar; do
    [ -z "$JAR" ] && [ -f "$j" ] && JAR="$j"
done
if [ -n "$JAR" ]; then
    JAR="$(cd "$(dirname "$JAR")" && pwd)/$(basename "$JAR")"
    if ! command -v java > /dev/null; then echo "java not found: install a Java runtime to run MARS"; JAR=""; fi
fi
[ -z "$JAR" ] && echo "MARS not found (set MARS_JAR=/path/to/Mars4_5.jar): only generating the assembly."

OUT_DIR="test/output"
mkdir -p "$OUT_DIR"
OUT_ABS="$(cd "$OUT_DIR" && pwd)"

echo "Running the compiler on every test with $EXEC"
[ -n "$JAR" ] && echo "(TAC = three-address instructions before -> after optimisation; executed = MIPS instructions run by MARS with -O0 -> -O1)"
echo "======================================================"
passed=0
failed=0

for file in test/*.c; do
    name=$(basename "$file" .c)
    rm -f "$OUT_DIR/$name.asm" "$OUT_DIR/$name.out"
    "$EXEC" "$file" "$OUT_DIR" > /dev/null 2> "$OUT_DIR/$name.log"
    status=$?

    if [ -f "test/expected/$name.err" ]; then              # a program with errors
        grep -v "^IR written\|^MIPS assembly written" "$OUT_DIR/$name.log" | tr -d '\r' > "$OUT_DIR/$name.err"
        if [ $status -ne 0 ] && [ ! -f "$OUT_DIR/$name.asm" ] && diff -q --strip-trailing-cr "test/expected/$name.err" "$OUT_DIR/$name.err" > /dev/null; then
            printf "[\033[32mPASS\033[0m] %-30s errors reported, no assembly generated\n" "$name"
            ((passed++))
        else
            printf "[\033[31mFAIL\033[0m] %-30s error messages differ\n" "$name"
            diff --strip-trailing-cr "test/expected/$name.err" "$OUT_DIR/$name.err" | head -n 10
            ((failed++))
        fi
        continue
    fi

    if [ $status -ne 0 ]; then
        printf "[\033[31mFAIL\033[0m] %-30s compilation failed\n" "$name"
        head -n 5 "$OUT_DIR/$name.log"
        ((failed++))
        continue
    fi
    if [ -z "$JAR" ]; then
        printf "[ -- ] %-30s assembly -> %s (not run)\n" "$name" "$OUT_DIR/$name.asm"
        continue
    fi

    input=/dev/null
    [ -f "test/$name.in" ] && input="$(pwd)/test/$name.in"
    args=""
    [ -f "test/$name.args" ] && args="pa $(cat "test/$name.args")"
    # run inside test/output, so files the program creates land there;
    # keep only what the program prints: drop Java's own notes ("Picked up ...",
    # "Created user preferences directory" on the first run) and the empty
    # line MARS adds at the end
    # "ic" makes MARS print the number of instructions executed as the last line
    runMars() {   # runMars <dir> <name> <output file> -> prints the instruction count
        (cd "$1" && java -jar "$JAR" nc ic "$2.asm" $args < "$input" 2>&1) \
            | grep -v "^Picked up\|java.util.prefs\|^INFO: Created user preferences" | tr -d '\r' > "$3.raw"
        # last lines: [program output] "" <count> "" -> keep the output, print the count
        awk -v out="$3" '{ l[NR] = $0 }
            END { n = NR; while (n > 0 && l[n] == "") n--; c = l[n]; n--
                  if (n > 0 && l[n] == "") n--
                  printf "" > out; for (i = 1; i <= n; i++) print l[i] > out; print c }' "$3.raw"
        rm -f "$3.raw"
    }
    count1=$(runMars "$OUT_ABS" "$name" "$OUT_ABS/$name.out")

    mkdir -p "$OUT_DIR/O0"                             # the same program without optimisation
    "$EXEC" -O0 "$file" "$OUT_DIR/O0" > /dev/null 2>&1
    count0=$(runMars "$OUT_ABS/O0" "$name" "$OUT_ABS/O0/$name.out")

    if [ -f "test/expected/$name.out" ] && diff -q "test/expected/$name.out" "$OUT_DIR/$name.out" > /dev/null \
       && diff -q "$OUT_DIR/$name.out" "$OUT_DIR/O0/$name.out" > /dev/null; then
        tac=$(sed -n 's/^# instructions: //p' "$OUT_DIR/$name.opt.ir")
        printf "[\033[32mPASS\033[0m] %-26s output matches | TAC %-11s | executed %7s -> %7s\n" "$name" "$tac" "$count0" "$count1"
        ((passed++))
    else
        printf "[\033[31mFAIL\033[0m] %-30s output differs from test/expected/%s.out\n" "$name" "$name"
        diff "test/expected/$name.out" "$OUT_DIR/$name.out" 2> /dev/null | head -n 10
        diff "$OUT_DIR/$name.out" "$OUT_DIR/O0/$name.out" > /dev/null || echo "  (-O0 and -O1 outputs differ)"
        ((failed++))
    fi
done

echo "======================================================"
echo "Tests passed: $passed"
echo "Tests failed: $failed"
[ $failed -eq 0 ]
