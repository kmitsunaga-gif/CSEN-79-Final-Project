#!/bin/sh
# run_app_tests.sh - app-level tests: runs the app on command files and compares its output
# with the exact expected output (docs/OUTPUT_FORMAT.md). Run from the project's top folder:
#
#     sh tests/run_app_tests.sh            (uses ./build/app)
#     sh tests/run_app_tests.sh path/to/app
#
# Each test is a pair of files in tests/scripts/:  NN_name.txt  and  NN_name.expected.txt
# STATS lines are dropped before comparing, the same way the instructor's scripts do.

APP=${1:-./build/app}
if [ ! -x "$APP" ]; then
    echo "app not found at $APP (run make first)"
    exit 2
fi

pass=0
fail=0
out=$(mktemp)
trap 'rm -f "$out"' EXIT

report_fail() {
    echo "FAIL  $1"
    fail=$((fail + 1))
}

# Runs one command file and compares it with its expected output.
run_case() {
    name=$1
    input=$2
    expected=$3
    "$APP" < "$input" > "$out" 2>/dev/null
    status=$?
    if [ $status -ne 0 ]; then
        report_fail "$name (app exited with status $status, e.g. a crash or failed assert)"
        return
    fi
    if grep -v '^STATS' "$out" | diff - "$expected" > /dev/null; then
        echo "pass  $name"
        pass=$((pass + 1))
    else
        report_fail "$name"
        echo "      < got   > expected"
        grep -v '^STATS' "$out" | diff - "$expected" | head -8 | sed 's/^/      /'
    fi
}

# 1. the instructor's sample
run_case "samples/p1_demo" samples/p1_demo.txt samples/p1_demo.expected.txt

# 2. every command file in tests/scripts/
for input in tests/scripts/*.txt; do
    case "$input" in *.expected.txt) continue ;; esac
    run_case "$(basename "$input" .txt)" "$input" "${input%.txt}.expected.txt"
done

# 3. STATS: prints at least one line, and every line starts with "STATS "
echo "STATS" | "$APP" > "$out" 2>/dev/null
if [ -s "$out" ] && ! grep -v '^STATS ' "$out" > /dev/null; then
    echo "pass  STATS lines start with 'STATS '"
    pass=$((pass + 1))
else
    report_fail "STATS lines start with 'STATS ' (got $(wc -l < "$out" | tr -d ' ') lines)"
fi

# 4. --quiet: only STATS lines are printed
"$APP" --quiet < samples/p1_demo.txt > "$out" 2>/dev/null
if [ -s "$out" ] && ! grep -v '^STATS ' "$out" > /dev/null; then
    echo "pass  --quiet prints only STATS lines"
    pass=$((pass + 1))
else
    report_fail "--quiet prints only STATS lines (first other line: $(grep -v '^STATS ' "$out" | head -1))"
fi

# 5. workloads W1-W3 from the generator: the app must not crash, and every line it prints
#    must be one of the formats in docs/OUTPUT_FORMAT.md (cancels of filled orders are expected
#    to print ERROR unknown order).
GEN=$(dirname "$APP")/gen_orderbook
P='[0-9]+\.[0-9]{2}'
ALLOWED="^(REST [0-9]+ [0-9]+ $P|TRADE [0-9]+ [0-9]+ [0-9]+ $P|CANCELLED [0-9]+ [0-9]+|UNFILLED [0-9]+ [0-9]+|(ASK|BID) $P [0-9]+ [0-9]+|END|#[0-9]+ PLACE [0-9]+ (BUY|SELL) [0-9]+ ($P|MKT)|#[0-9]+ FILL [0-9]+ [0-9]+ $P|#[0-9]+ CANCEL [0-9]+ [0-9]+|#[0-9]+ UNFILLED [0-9]+ [0-9]+|ERROR (unknown order|duplicate id) [0-9]+|STATS .*)$"
if [ -x "$GEN" ]; then
    work=$(mktemp)
    for W in W1 W2 W3; do
        "$GEN" --workload $W --n 20000 --seed 42 > "$work"
        "$APP" < "$work" > "$out" 2>/dev/null
        status=$?
        bad=$(grep -Ev "$ALLOWED" "$out" | head -1)
        if [ $status -ne 0 ]; then
            report_fail "workload $W (app exited with status $status)"
        elif [ -n "$bad" ]; then
            report_fail "workload $W (unexpected line: $bad)"
        else
            echo "pass  workload $W, 20000 commands"
            pass=$((pass + 1))
        fi
    done
    rm -f "$work"
else
    echo "skip  workloads ($GEN not found)"
fi

echo
echo "app tests: $pass passed, $fail failed"
[ $fail -eq 0 ]
