#!/bin/bash
# Runs the intermediate code generator over every test case in test/.
#
#   ./run.sh ./icg
#
# For each test/<name>.c the IR is written to test/output/<name>.ir and the
# generator's messages to test/output/<name>.log. The result is compared with
# test/expected/<name>.ir (programs that compile) or
# test/expected/<name>.err (programs with errors, which produce no IR).

EXEC="${1:-./icg}"

if [ ! -x "$EXEC" ]; then
    echo "Executable '$EXEC' not found. Build it first with: make"
    echo "Usage: ./run.sh <executable_path>"
    exit 1
fi

OUT_DIR="test/output"
mkdir -p "$OUT_DIR"

echo "Running intermediate code generation tests with $EXEC"
echo "======================================================"

passed=0
failed=0

for file in test/*.c; do
    name=$(basename "$file" .c)
    rm -f "$OUT_DIR/$name.ir"
    "$EXEC" "$file" "$OUT_DIR" > /dev/null 2> "$OUT_DIR/$name.log"
    status=$?

    if [ -f "test/expected/$name.ir" ]; then
        if [ $status -eq 0 ] && diff -q --strip-trailing-cr "test/expected/$name.ir" "$OUT_DIR/$name.ir" > /dev/null; then
            printf "[\033[32mPASS\033[0m] %-32s IR -> %s\n" "$name" "$OUT_DIR/$name.ir"
            ((passed++))
        else
            printf "[\033[31mFAIL\033[0m] %-32s IR differs from test/expected/%s.ir\n" "$name" "$name"
            diff --strip-trailing-cr "test/expected/$name.ir" "$OUT_DIR/$name.ir" 2>/dev/null | head -n 10
            cat "$OUT_DIR/$name.log" | head -n 5
            ((failed++))
        fi
    elif [ -f "test/expected/$name.err" ]; then
        grep -v "^IR written" "$OUT_DIR/$name.log" | tr -d '\r' > "$OUT_DIR/$name.err"
        if [ $status -ne 0 ] && diff -q --strip-trailing-cr "test/expected/$name.err" "$OUT_DIR/$name.err" > /dev/null; then
            printf "[\033[32mPASS\033[0m] %-32s errors reported, no IR generated\n" "$name"
            ((passed++))
        else
            printf "[\033[31mFAIL\033[0m] %-32s error messages differ\n" "$name"
            diff --strip-trailing-cr "test/expected/$name.err" "$OUT_DIR/$name.err" | head -n 10
            ((failed++))
        fi
    else
        printf "[ -- ] %-32s no expected output; exit code %d\n" "$name" "$status"
    fi
done

echo "======================================================"
echo "Tests passed: $passed"
echo "Tests failed: $failed"

[ $failed -eq 0 ]
