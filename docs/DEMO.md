# How to run the demo

Run every command from the project's top folder.

## 1. Setup (once)

```
make                          # build everything
sh bench/make_workloads.sh    # make the W1, W2, W3 workloads (seed 42)
```

## 2. The in-class demo

```
bash demo/run_demo.sh
```

Press **Enter** to move to the next step. It shows:

1. **Building the book:** sellers and buyers whose prices don't meet, so every order rests.
2. **A large buy sweeping three price levels:** best price first, oldest order first at each price.
3. **A cancel:** the order is removed, and cancelling it again is an error.
4. **A market sell:** sells to the highest buyers first.
5. **History:** each user's events, with the command that caused them.
6. **Live swap:** the W2 workload on our AVL tree (`--impl=main`) vs. the same tree with balancing turned off (`--impl=bst`), showing STATS and time.

To run it straight through without pressing Enter:

```
bash demo/run_demo.sh --no-pause
```

## 3. The second live swap (lab)

```
bash demo/run_lab.sh
```

The W1 workload (1,000,000 commands) on our AVL tree ID index (`--impl=main`) vs. a hash map (`--impl=hash`).

## Running pieces by hand

```
./build/app demo/demo.txt                                    # the demo commands, all at once
./build/app demo/demo.txt | diff - demo/demo.expected.txt    # no output = correct
./build/app samples/p1_demo.txt                              # the professor's sample
```

Live swap by hand:

```
{ cat workloads/W2_100000.txt; echo STATS; } | ./build/app --quiet --impl=main
{ cat workloads/W2_100000.txt; echo STATS; } | ./build/app --quiet --impl=bst
```

All `--impl` options: `main` (ours), `alt` (STL), `bst` (no balancing), `hash` (hash-map ID index).
