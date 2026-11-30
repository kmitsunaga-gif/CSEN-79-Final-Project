#!/bin/bash
# demo/run_demo.sh - runs the whole in-class demo, one step at a time.
#
#   bash demo/run_demo.sh            the full demo: press Enter to move to the next step
#   bash demo/run_demo.sh --no-pause  run everything without stopping (for rehearsing or checking)
#
# What it does:
#   0. Setup: builds the project and makes the workload files (skips what already exists),
#      then checks the demo output still matches demo/demo.expected.txt.
#   1. The app: replays demo/demo.txt step by step. Each step shows its commands, then the
#      output those commands printed. The book carries over from step to step.
#   2. The live swap: the same workload on different structures, showing STATS and the time.
#        a) W2 (prices only rise), --impl=main vs --impl=bst   (the price-level tree)
#        b) W1, 1,000,000 commands, --impl=main vs --impl=hash  (the order-ID index)

PAUSE=1
if [ "$1" = "--no-pause" ]; then
    PAUSE=0
fi

DEMO=demo/demo.txt
EXPECTED=demo/demo.expected.txt
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# Waits for Enter (unless --no-pause), then clears the screen for the next part.
next() {
    if [ "$PAUSE" = 1 ]; then
        echo
        read -r -p "-- press Enter: $1 --"
        clear
    else
        echo
        echo "---------- $1 ----------"
    fi
}

title() {
    echo "=================================================================="
    echo "  $1"
    echo "=================================================================="
}

# Runs one workload with STATS added at the end, and prints its STATS lines and its time.
swap_run() {
    local file=$1 impl=$2
    echo
    echo ">>> ./build/app --quiet --impl=$impl $file"
    local start end
    start=$(perl -MTime::HiRes=time -e 'printf "%.3f", time')
    { cat "$file"; echo STATS; } | ./build/app --quiet --impl="$impl"
    end=$(perl -MTime::HiRes=time -e 'printf "%.3f", time')
    echo "time: $(perl -e "printf '%.2f', $end - $start") seconds"
}

# ---------------------------------------------------------------- 0. setup
echo "Setting up (build + workloads)..."
make > "$TMP/make.log" 2>&1 || { cat "$TMP/make.log"; echo "make failed"; exit 1; }
sh bench/make_workloads.sh > /dev/null || { echo "making workloads failed"; exit 1; }

if ./build/app "$DEMO" | diff -q - "$EXPECTED" > /dev/null; then
    echo "Ready: demo output matches $EXPECTED"
else
    echo "WARNING: demo output no longer matches $EXPECTED (check before presenting)"
fi
next "start the demo"

# ---------------------------------------------------------------- 1. the app
# Split demo.txt into steps. A step starts at a line beginning with "# --- Step".
awk -v dir="$TMP" '
    /^# --- Step/ { n++ }
    n > 0 { print > (dir "/step" n ".txt") }
' "$DEMO"
STEPS=$(ls "$TMP"/step*.txt | wc -l | tr -d ' ')

title "Part 1: the order book   (demo/demo.txt)"
: > "$TMP/sofar.txt"
PRINTED=0
for i in $(seq 1 "$STEPS"); do
    STEP="$TMP/step$i.txt"
    echo
    sed -n '1p' "$STEP" | sed 's/^# //'          # the step's title line
    grep '^#' "$STEP" | sed '1d; s/^# /   /'     # its explanation
    echo
    grep -v '^#' "$STEP" | grep -v '^[[:space:]]*$' | sed 's/^/  > /'   # its commands
    echo

    # Run every step so far, and print only the lines this step added.
    cat "$STEP" >> "$TMP/sofar.txt"
    ./build/app "$TMP/sofar.txt" > "$TMP/out.txt"
    tail -n +"$((PRINTED + 1))" "$TMP/out.txt"
    PRINTED=$(wc -l < "$TMP/out.txt" | tr -d ' ')

    if [ "$i" -lt "$STEPS" ]; then
        next "step $((i + 1))"
    fi
done
next "the live swap"

# ---------------------------------------------------------------- 2. the live swap
title "Part 2a: live swap - the price-level tree   (W2, 100,000 commands)"
echo "W2: prices only rise, so every new price is the largest so far."
swap_run workloads/W2_100000.txt main
swap_run workloads/W2_100000.txt bst
next "the ID index swap"

title "Part 2b: live swap - the order-ID index   (W1, 1,000,000 commands)"
echo "Same app, but CANCEL finds orders by ID in a hash map instead of our AVL tree."
swap_run workloads/W1_1000000.txt main
swap_run workloads/W1_1000000.txt hash

echo
title "Demo finished"
