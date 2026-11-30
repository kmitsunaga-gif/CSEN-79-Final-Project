#!/bin/sh

#  run_bench.sh
#  CSEN79_StockBook_Project
#
#  Created by Emily Chen on 2026/11/30.
#
# bench/run_bench.sh - run M1 command stats and M2 replay benchmarks across all
# data-structure implementations, workloads, and sizes.
#
# Usage:
#   sh bench/run_bench.sh [m1_workload_file] [m1_workload_name]
#
# Defaults:
#   m1_workload_file = workloads/W1_10000.txt
#   m1_workload_name = W1

set -eu

BENCH_COUNTER="${BENCH_COUNTER:-./build/bench}"
BENCH_FAST="${BENCH_FAST:-./build-fast/bench}"
BENCH_DLL_COUNTER="${BENCH_DLL_COUNTER:-./build/bench_dll_csv}"
BENCH_DLL_FAST="${BENCH_DLL_FAST:-./build-fast/bench_dll_csv}"

M1_FILE="${1:-workloads/W1_10000.txt}"
M1_WORKLOAD="${2:-W1}"

M1_CSV="results/m1_stats.csv"
M2_CSV="results/m2_replay.csv"
M2_FAST_CSV="results/m2_replay_fast.csv"
M4_FILE="${M4_FILE:-workloads/W4_100000.txt}"
M4_CSV="results/m4_worst.csv"
M5_CSV="results/m5_memory.csv"
DLL_CSV="results/doubly_linked_list_bench.csv"

WORKLOADS="W1 W2 W3"
SIZES="1000 10000 100000 1000000"
IMPLS="main bst alt hash"

if [ ! -x "$BENCH_COUNTER" ]; then
    echo "error: $BENCH_COUNTER not found or not executable; run 'make' first" >&2
    exit 1
fi

if [ ! -f "$M1_FILE" ]; then
    echo "error: M1 workload file '$M1_FILE' not found; run 'sh bench/make_workloads.sh' first" >&2
    exit 1
fi

mkdir -p results

# 1. M1: per-command comparison and visit stats (requires counters enabled)
rm -f "$M1_CSV"
for impl in $IMPLS; do
    "$BENCH_COUNTER" m1 "$M1_FILE" "$M1_WORKLOAD" "$impl" "$M1_CSV"
done

# 2a. M2: scaling replay timings + counters across W1-W3 and sizes 1000..1000000
rm -f "$M2_CSV"
for w in $WORKLOADS; do
    for n in $SIZES; do
        file="workloads/${w}_${n}.txt"
        if [ ! -f "$file" ]; then
            echo "error: missing workload '$file'; run 'sh bench/make_workloads.sh' first" >&2
            exit 1
        fi
        for impl in $IMPLS; do
            "$BENCH_COUNTER" time "$file" "$w" "$impl" "$M2_CSV"
        done
    done
done

# 2b. M5: live heap memory per stored order across W1-W3 and sizes 1000..1000000
rm -f "$M5_CSV"
for w in $WORKLOADS; do
    for n in $SIZES; do
        file="workloads/${w}_${n}.txt"
        if [ ! -f "$file" ]; then
            echo "error: missing workload '$file'; run 'sh bench/make_workloads.sh' first" >&2
            exit 1
        fi
        for impl in $IMPLS; do
            "$BENCH_COUNTER" mem "$file" "$w" "$impl" "$M5_CSV"
        done
    done
done

# 3. Optional M2 counter-free timings if ./build-fast/bench exists (from 'make fast')
if [ -x "$BENCH_FAST" ]; then
    rm -f "$M2_FAST_CSV"
    for w in $WORKLOADS; do
        for n in $SIZES; do
            file="workloads/${w}_${n}.txt"
            for impl in $IMPLS; do
                "$BENCH_FAST" time "$file" "$w" "$impl" "$M2_FAST_CSV"
            done
        done
    done
fi

# 4. Optional M4: custom worst-case workload if generated
if [ -f "$M4_FILE" ]; then
    rm -f "$M4_CSV"
    for impl in $IMPLS; do
        "$BENCH_COUNTER" time "$M4_FILE" "W4" "$impl" "$M4_CSV"
    done
    echo "Wrote $M4_CSV"
fi

# 5. Doubly linked list CSV benchmark
if [ -x "$BENCH_DLL_COUNTER" ]; then
    rm -f "$DLL_CSV"
    "$BENCH_DLL_COUNTER"
fi
if [ -x "$BENCH_DLL_FAST" ]; then
    "$BENCH_DLL_FAST"
fi

# to indicate where the memory leaks are
if [ -f "results/bench_leak.txt" ]; then
    echo "Leak report available at results/bench_leak.txt"
fi

echo "Wrote $M1_CSV, $M2_CSV, and $M5_CSV"
if [ -x "$BENCH_FAST" ]; then
    echo "Wrote $M2_FAST_CSV"
fi
