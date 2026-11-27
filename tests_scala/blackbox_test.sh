#!/usr/bin/env bash
#
# Blackbox test of the IFJ26 compiler
#
# Phases:
#   1. build      - builds the compiler with make (exit code 100 on failure)
#   2. compile    - compiles every .scala file that has a matching .ifjc file
#   3. interpret  - runs ifj26code on the compiler's output and on the reference
#                   .ifjc file and compares the two outputs
#   4. report     - prints the result of every case
#   5. cleanup    - deletes the temporary files
#
# Exit codes:
#   0    all cases succeeded
#   100  the build failed or ifj26code is missing
#   N    exit code of the first case the compiler failed on
#   101  the compiler succeeded everywhere, but at least one output differed
#
# Usage: ./blackbox_test.sh   (it can be run from any directory)

set -u
shopt -s nullglob

TEST_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$TEST_DIR")"
COMPILER="$PROJECT_DIR/ifj"
INTERPRETER="$TEST_DIR/ifj26code"

TMP_DIR=""

# Phase 5: the temporary files are deleted however the script ends
cleanup() {
    if [[ -n "$TMP_DIR" && -d "$TMP_DIR" ]]; then
        rm -rf "$TMP_DIR"
    fi
}
trap cleanup EXIT

# ---------------------------------------------------------------------------
# Phase 1: build
# ---------------------------------------------------------------------------
if ! make -C "$PROJECT_DIR" >&2; then
    echo "ERROR: building the project with make failed" >&2
    exit 100
fi
if [[ ! -x "$COMPILER" ]]; then
    echo "ERROR: make succeeded, but the binary '$COMPILER' was not created" >&2
    exit 100
fi

TMP_DIR="$(mktemp -d)" || { echo "ERROR: could not create a temporary directory" >&2; exit 100; }

# results of every case, indexed by the case name
declare -A RESULT      # PASS or FAIL
declare -A PHASE       # phase the case failed in
declare -A DETAIL      # exit codes and a short reason
CASES=()

first_failure_code=0

# ---------------------------------------------------------------------------
# Phase 2: compile every .scala file that has a matching .ifjc file
# ---------------------------------------------------------------------------
for scala_file in "$TEST_DIR"/*.scala; do
    name="$(basename "$scala_file" .scala)"
    if [[ ! -f "$TEST_DIR/$name.ifjc" ]]; then
        continue
    fi
    CASES+=("$name")

    compiled="$TMP_DIR/$name.compiled.ifjc"
    "$COMPILER" < "$scala_file" > "$compiled"
    code=$?

    if [[ $code -ne 0 ]]; then
        {
            echo "=== $name: compiler exited with code $code, its output:"
            cat "$compiled"
        } >&2
        rm -f "$compiled"
        RESULT[$name]="FAIL"
        PHASE[$name]="compile"
        DETAIL[$name]="compiler exit code $code"
        if [[ $first_failure_code -eq 0 ]]; then
            first_failure_code=$code
        fi
    fi
done

# .ifjc files without a matching .scala file can't be compiled, they fail in the next phase
for ifjc_file in "$TEST_DIR"/*.ifjc; do
    name="$(basename "$ifjc_file" .ifjc)"
    if [[ ! -f "$TEST_DIR/$name.scala" ]]; then
        CASES+=("$name")
    fi
done

# ---------------------------------------------------------------------------
# Phase 3: run ifj26code on both versions and compare the outputs
# ---------------------------------------------------------------------------
if [[ ! -f "$INTERPRETER" || ! -x "$INTERPRETER" ]]; then
    echo "ERROR: the interpreter '$INTERPRETER' is missing or not executable" >&2
    exit 100
fi

for ifjc_file in "$TEST_DIR"/*.ifjc; do
    name="$(basename "$ifjc_file" .ifjc)"
    if [[ -n "${RESULT[$name]:-}" ]]; then
        continue    # already failed in the compile phase
    fi

    compiled="$TMP_DIR/$name.compiled.ifjc"
    if [[ ! -f "$compiled" ]]; then
        RESULT[$name]="FAIL"
        PHASE[$name]="interpret"
        DETAIL[$name]="no matching .scala file, nothing to compare with"
        continue
    fi

    actual="$TMP_DIR/$name.actual.out"
    expected="$TMP_DIR/$name.expected.out"

    "$INTERPRETER" "$compiled" < /dev/null > "$actual"
    actual_code=$?
    "$INTERPRETER" "$ifjc_file" < /dev/null > "$expected"
    expected_code=$?

    if cmp -s "$actual" "$expected"; then
        RESULT[$name]="PASS"
        DETAIL[$name]="ifj26code exit codes: compiled $actual_code, reference $expected_code"
    else
        RESULT[$name]="FAIL"
        PHASE[$name]="interpret"
        DETAIL[$name]="outputs differ, ifj26code exit codes: compiled $actual_code, reference $expected_code"
        {
            echo "=== $name: output of the compiled program (-) vs the reference program (+):"
            diff -u --label compiled --label reference "$actual" "$expected"
        } >&2
    fi
done

# ---------------------------------------------------------------------------
# Phase 4: report
# ---------------------------------------------------------------------------
passed=0
failed=0
echo
echo "Blackbox test results:"
for name in "${CASES[@]}"; do
    if [[ "${RESULT[$name]}" == "PASS" ]]; then
        passed=$((passed + 1))
        printf '  PASS  %-30s (%s)\n' "$name" "${DETAIL[$name]}"
    else
        failed=$((failed + 1))
        printf '  FAIL  %-30s phase: %-9s (%s)\n' "$name" "${PHASE[$name]}" "${DETAIL[$name]}"
    fi
done
echo "Total: ${#CASES[@]}, passed: $passed, failed: $failed"

# Phase 5 (cleanup) runs in the EXIT trap
if [[ $first_failure_code -ne 0 ]]; then
    exit "$first_failure_code"
fi
if [[ $failed -ne 0 ]]; then
    exit 101
fi
exit 0

# =============================================================================
# INFORMACE O GENEROVÁNÍ KÓDU POMOCÍ AI
# =============================================================================
# Tento skript byl vygenerován pomocí umělé inteligence (AI).
# Použitý model: Claude Opus 5.5
#
# Znění promptu:
# "Create a new file in the tests_scala folder called "blackbox_test.sh" containing a bash script
# that does the following in this order:
#
# 1. Compile the project binary using make, exit code 100 if it fails
# 2. Run the resulting binary once for each .scala file in the tests_scala folder with the exception
# of files that don't have a corresponding .ifjc file. Use that .scala file as the binary's stdin
# input. Save stdout output of each successful case in a temporary file if necessary. If the exit
# code of a case is not 0, print the output to stderr and exit the script with the same exit code
# as the binary. If multiple cases fail, use the exit code of the first one. Exit the script only
# after all successful cases have been processed in the next step.
# 3. Run the program ifj26code, which should be in the same folder and is a dependency for the test
# (exit code 100 if it's not present), twice for each .ifjc file in the tests_scala folder. The
# first run should use the output of the project binary run which used the corresponding .scala
# file as input and save its output. The second run should use the .ifjc file itself as input and
# also save its output. The two outputs are then compared and the case is considered successful if
# they are the same and failed if they are different.
# 4. Report which cases succeeded and which failed along with which phase of the script they failed
# in and the exit code.
# 5. Delete all temporary files if any were created.
#
# As the name implies, the test is a blackbox test and should therefore not know how the programs
# actually work under the surface."
# =============================================================================
