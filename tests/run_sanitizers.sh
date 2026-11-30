#!/bin/sh
# tests/run_sanitizers.sh - builds everything with AddressSanitizer + UndefinedBehaviorSanitizer,
# runs the unit tests and the app under them, and saves the output in logs/.
#
#   sh tests/run_sanitizers.sh
#
# Run it from the project's top folder. It writes:
#   logs/asan_tests.txt   the unit tests under ASan + UBSan
#   logs/asan_app.txt     the app under ASan + UBSan: the sample, the demo, every test script,
#                         and W1/W2/W3 (100,000 commands) on every --impl
#   logs/leaks_app.txt    macOS only: the `leaks` tool, because ASan cannot detect leaks on macOS
#                         (on Linux, ASan's LeakSanitizer checks leaks in the two logs above)
#
# A clean run means: every program exits with status 0 and no sanitizer reports anything.

BUILD=build-asan
LOGS=logs
IMPLS="main alt bst hash"
SYSTEM=$(uname -s)

# Stop at the first problem a sanitizer finds, and show where it happened.
export UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1"
if [ "$SYSTEM" = "Linux" ]; then
    export ASAN_OPTIONS="detect_leaks=1"        # LeakSanitizer: leaks fail the run
fi

mkdir -p "$LOGS"

# ---------- build ----------
echo "Building with -DSANITIZE=ON into $BUILD/ ..."
cmake -S . -B "$BUILD" -DSANITIZE=ON > /dev/null || exit 1
cmake --build "$BUILD" -j > /dev/null 2>&1 || { echo "build failed: run cmake --build $BUILD"; exit 1; }
cmake -S . -B build > /dev/null && cmake --build build --target gen_orderbook > /dev/null 2>&1 || { echo "could not build gen_orderbook"; exit 1; }

# A few lines at the top of each log: when, where, and how it was built.
header() {
    echo "$1"
    echo "date:      $(date)"
    echo "machine:   $(uname -sm)"
    echo "compiler:  $(c++ --version 2>/dev/null | head -1)"
    echo "build:     cmake -DSANITIZE=ON  (-fsanitize=address,undefined -fno-omit-frame-pointer -g -O2)"
    if [ "$SYSTEM" = "Linux" ]; then
        echo "leaks:     checked by LeakSanitizer (ASAN_OPTIONS=detect_leaks=1)"
    else
        echo "leaks:     not checked by ASan on $SYSTEM; see logs/leaks_app.txt"
    fi
    echo
}

FAILED=0

# ---------- 1. unit tests ----------
{
    header "Unit tests under AddressSanitizer + UBSan"
    echo "\$ ./$BUILD/tests"
    ./$BUILD/tests 2>&1
    STATUS=$?
    echo
    echo "exit status: $STATUS"
} > "$LOGS/asan_tests.txt"
if grep -q "exit status: 0" "$LOGS/asan_tests.txt" && ! grep -q -E "ERROR: (Address|Leak)Sanitizer|runtime error" "$LOGS/asan_tests.txt"; then
    echo "unit tests: clean"
else
    echo "unit tests: PROBLEM (see $LOGS/asan_tests.txt)"
    FAILED=1
fi

# ---------- 2. the app ----------
# Runs the app on one input, keeps only what the sanitizers print (stderr), and records the result.
run_app() {
    INPUT=$1
    IMPL=$2
    echo "\$ ./$BUILD/app --impl=$IMPL $INPUT"
    ./$BUILD/app --impl="$IMPL" "$INPUT" > /dev/null 2> "$TMPERR"
    STATUS=$?
    # The app's own errors (bad input, unknown order) go to stdout; stderr only has sanitizer
    # reports, plus our own "Error:" messages for bad command-line flags.
    if [ "$STATUS" -eq 0 ] && ! grep -q -E "ERROR: (Address|Leak)Sanitizer|runtime error" "$TMPERR"; then
        echo "    exit 0, no sanitizer errors"
    else
        echo "    exit $STATUS, SANITIZER REPORT:"
        cat "$TMPERR"
        APP_FAILED=1
    fi
}

TMPERR=$(mktemp)
TMPW=$(mktemp -d)
for W in W1 W2 W3; do
    ./build/gen_orderbook --workload "$W" --n 100000 --seed 42 > "$TMPW/$W.txt"
done

APP_FAILED=0
{
    header "The app under AddressSanitizer + UBSan"
    echo "--- the professor's sample and our demo, on every --impl ---"
    for IMPL in $IMPLS; do
        run_app samples/p1_demo.txt "$IMPL"
        run_app demo/demo.txt "$IMPL"
    done
    echo
    echo "--- every app test script (tests/scripts/), --impl=main ---"
    for f in tests/scripts/*.txt; do
        case "$f" in *.expected.txt) continue ;; esac
        run_app "$f" main
    done
    echo
    echo "--- W1, W2, W3 (100,000 commands each, seed 42) on every --impl ---"
    for W in W1 W2 W3; do
        for IMPL in $IMPLS; do
            run_app "$TMPW/$W.txt" "$IMPL"
        done
    done
    echo
    if [ "$APP_FAILED" -eq 0 ]; then
        echo "RESULT: every run exited 0 with no sanitizer errors"
    else
        echo "RESULT: at least one run had a sanitizer error (see above)"
    fi
} > "$LOGS/asan_app.txt"
sed -i.bak "s#$TMPW/#workloads/gen_seed42_#g" "$LOGS/asan_app.txt" && rm -f "$LOGS/asan_app.txt.bak"

if grep -q "RESULT: every run exited 0" "$LOGS/asan_app.txt"; then
    echo "app:        clean"
else
    echo "app:        PROBLEM (see $LOGS/asan_app.txt)"
    FAILED=1
fi

# ---------- 3. macOS: leaks ----------
if [ "$SYSTEM" = "Darwin" ]; then
    {
        echo "Leak check with the macOS leaks tool (normal build, not ASan)"
        echo "date:      $(date)"
        echo "machine:   $(uname -sm)"
        echo
        for IMPL in $IMPLS; do
            echo "\$ leaks --atExit -- ./build/app --quiet --impl=$IMPL W1 (100,000 commands, seed 42)"
            leaks --atExit -- ./build/app --quiet --impl="$IMPL" "$TMPW/W1.txt" 2>&1 | grep -E "leaks for|Process [0-9]+:"
            echo
        done
    } > "$LOGS/leaks_app.txt"
    if grep -q "leaks for" "$LOGS/leaks_app.txt" && ! grep "leaks for" "$LOGS/leaks_app.txt" | grep -v -q " 0 leaks for"; then
        echo "leaks:      clean (0 leaks)"
    else
        echo "leaks:      CHECK $LOGS/leaks_app.txt"
        FAILED=1
    fi
fi

rm -rf "$TMPERR" "$TMPW"
echo
if [ "$FAILED" -eq 0 ]; then
    echo "All clean. Logs saved in $LOGS/"
else
    echo "Something needs a look. Logs saved in $LOGS/"
    exit 1
fi
