#!/bin/bash
# demo/run_lab.sh - the second live swap, for lab: the order-ID index.
#
#   bash demo/run_lab.sh             press Enter between runs
#   bash demo/run_lab.sh --no-pause  run straight through
#
# Runs W1 (1,000,000 commands, seed 42) twice and shows STATS and the time:
#   --impl=main   the order-ID index is our AVL tree (AvlMap)
#   --impl=hash   the order-ID index is the STL hash table (std::unordered_map)
# Every other structure is the same in both runs, so only the id_index line changes.
# (The first swap, the price-level tree on W2, is in demo/run_demo.sh.)

PAUSE=1
if [ "$1" = "--no-pause" ]; then
    PAUSE=0
fi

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

echo "Ready."
next "the ID index swap"

title "Live swap - the order-ID index   (W1, 1,000,000 commands)"
echo "Same app, but CANCEL finds orders by ID in a hash map instead of our AVL tree."
swap_run workloads/W1_1000000.txt main
swap_run workloads/W1_1000000.txt hash

echo
title "Lab swap finished"
