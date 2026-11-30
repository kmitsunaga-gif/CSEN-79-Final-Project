#!/bin/sh
# bench/make_workloads.sh - generate every benchmark workload from fixed seeds.
#
#   sh bench/make_workloads.sh          make every workload (skips files that already exist)
#   sh bench/make_workloads.sh clean    delete the workloads/ folder (do this before submitting)
#
# Run it from the project's top folder after `make`.
#
# The workload files go in workloads/. That folder is ignored by git: the files are large
# (the 1,000,000-command ones are about 20 MB each) and can always be rebuilt from the seed.
#
# What was generated is recorded in results/workloads.csv, which IS committed: the workload,
# size, seed, the exact command, the number of lines, and a checksum. Anyone can rerun this
# script and compare checksums to confirm they got exactly the same files.

GEN=./build/gen_orderbook
OUT=workloads
MANIFEST=results/workloads.csv

SEED=42                                  # the same seed for every workload and size
USERS=1000                               # number of different user names (generator default)
WORKLOADS="W1 W2 W3"                     # W1 realistic, W2 prices only rise, W3 90% cancels
SIZES="1000 10000 100000 1000000"        # N for M2 scaling (log-log plot)

if [ "$1" = "clean" ]; then
    rm -rf "$OUT"
    echo "Deleted $OUT/"
    exit 0
fi

if [ ! -x "$GEN" ]; then
    echo "$GEN not found: run make first"
    exit 1
fi

mkdir -p "$OUT" results
echo "workload,n,seed,users,file,lines,cksum,command" > "$MANIFEST"

for W in $WORKLOADS; do
    for N in $SIZES; do
        FILE="$OUT/${W}_${N}.txt"
        CMD="$GEN --workload $W --n $N --seed $SEED --users $USERS"

        if [ -f "$FILE" ]; then
            echo "exists  $FILE"
        else
            $CMD > "$FILE" || { echo "failed: $CMD"; exit 1; }
            echo "made    $FILE"
        fi

        LINES=$(wc -l < "$FILE" | tr -d ' ')
        SUM=$(cksum < "$FILE" | cut -d ' ' -f 1)
        echo "$W,$N,$SEED,$USERS,$FILE,$LINES,$SUM,$CMD" >> "$MANIFEST"
    done
done

echo
echo "Wrote $MANIFEST"
