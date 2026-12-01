# How to run the demo and check the project

Run every command from the project's top folder.

## 1. Setup (once)

```
make                          # build everything (app, tests, benchmarks, workload generator)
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

## 4. Checking correctness

```
make test                     # all unit tests (expect: 240 passed)
sh tests/run_app_tests.sh     # app tests: tests/scripts/*.txt vs. the expected output
make sample                   # the professor's sample (no diff output = pass)
./build/app demo/demo.txt | diff - demo/demo.expected.txt && echo DEMO OK
```

All four `--impl` options give identical output:

```
for i in alt bst hash; do
  diff <(./build/app workloads/W1_100000.txt) <(./build/app --impl=$i workloads/W1_100000.txt) > /dev/null && echo "$i SAME"
done
```

## 5. Memory checks (sanitizers and leaks)

The saved, clean results are in `logs/`. To rerun them:

**AddressSanitizer + UBSan (Mac or Linux):**

```
sh tests/run_sanitizers.sh    # builds build-asan, runs the tests and the app, writes logs/
```

or, quicker:

```
make asan                     # builds with ASan + UBSan, runs the tests and the sample
```

A clean run prints `unit tests: clean` and `app: clean`, with no `ERROR: AddressSanitizer` lines.

**Leaks on a Mac** (ASan on macOS cannot detect leaks):

```
leaks --atExit -- ./build/app --quiet workloads/W1_100000.txt
```

A clean run ends with `0 leaks for 0 total leaked bytes`.

**Valgrind on Linux** (use this if `make asan` fails with `cannot find libasan.so`):

```
valgrind --leak-check=full --error-exitcode=1 ./build/tests
valgrind --leak-check=full --error-exitcode=1 ./build/app samples/p1_demo.txt > /dev/null
```

A clean run ends with `All heap blocks were freed -- no leaks are possible` and
`ERROR SUMMARY: 0 errors`. (The tests take a few minutes under Valgrind.)

## 6. Benchmarks

```
sh bench/make_workloads.sh    # the workloads, seed 42 (results/workloads.csv lists each file)
make bench                    # runs the benchmarks; see the README for every benchmark target
```

Results are in `results/` and plots in the plots folder listed in the README.

## Running pieces by hand

```
./build/app demo/demo.txt                       # the demo commands, all at once
./build/app samples/p1_demo.txt                 # the professor's sample
./build/app --impl=bst samples/p1_demo.txt      # any --impl: main, alt, bst, hash
```

Live swap by hand:

```
{ cat workloads/W2_100000.txt; echo STATS; } | ./build/app --quiet --impl=main
{ cat workloads/W2_100000.txt; echo STATS; } | ./build/app --quiet --impl=bst
```
