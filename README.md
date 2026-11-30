# Stock Exchange Order Book — CSEN 79 Project 1, Team 7

Isha Goyalia · Joseph Gutierrez · Kimi Mitsunaga · Nuo Chen

A command-line order book for one stock. People send buy and sell orders; the program matches
them by **best price first, then oldest order first**, keeps any leftover on the book, and lets
any resting order be cancelled by its ID.

The core data structures are **built by hand** (an AVL tree, a doubly linked list, and a
dynamic array). A command-line flag swaps them for other structures so we can compare speed.

---

## Build

Needs a C++17 compiler and CMake. From the project folder:

```
make
```

This builds `build/app` (the order book), `build/tests` (the unit tests), `build/bench`
(the benchmarks), and `build/gen_orderbook` (makes test workloads).

---

## Run

```
./build/app samples/p1_demo.txt          # run the commands in a file
./build/app < samples/p1_demo.txt        # same, from standard input
./build/app                              # type commands yourself (Ctrl+D to stop)
```

### Flags

| Flag | What it does |
| --- | --- |
| `--impl=main` | **Default.** Our hand-built structures |
| `--impl=alt` | STL versions (`std::map`, `std::list`, `std::vector`) |
| `--impl=bst` | Like `main`, but the price tree has balancing turned off |
| `--impl=hash` | Like `main`, but orders are found by ID with a hash map (`std::unordered_map`) |
| `--quiet` | Print only `STATS` lines (for timing) |

Example: `./build/app --quiet --impl=bst workload.txt`

All four `--impl` options give **exactly the same output**. Only the speed and the counters change.

### Commands

| Command | Example | Output |
| --- | --- | --- |
| `BUY <user> <id> <qty> <price>` | `BUY ann 1 100 50.25` | `TRADE` lines, then `REST` if anything is left |
| `SELL <user> <id> <qty> <price>` | `SELL bob 2 50 50.00` | same as BUY |
| `MARKET BUY\|SELL <user> <id> <qty>` | `MARKET SELL cy 3 80` | `TRADE` lines, then `UNFILLED` if the book ran out |
| `CANCEL <id>` | `CANCEL 1` | `CANCELLED <id> <qty left>` or `ERROR unknown order <id>` |
| `BOOK [depth]` | `BOOK 3` | best asks, then best bids, then `END` (default depth 5) |
| `HISTORY <user> [n]` | `HISTORY ann` | that user's events, then `END` |
| `STATS` | `STATS` | operation counters for each structure |

Lines starting with `#` and blank lines are skipped. Bad input prints `ERROR bad command` or
`ERROR unknown command`. The exact format is in `docs/OUTPUT_FORMAT.md`.

---

## How it works

| Job | Structure | Why |
| --- | --- | --- |
| Price levels (buy side, sell side) | **AVL tree** (`AvlMap`) | Best price is always first; stays balanced, so every search is O(log n) |
| Orders at one price | **Doubly linked list** | Oldest order is at the front (first in, first out) |
| Find an order by ID (for CANCEL) | **AVL tree** from ID to the order's spot in its list | Cancel finds the order in O(log n) and removes it in **O(1)** |
| Each user's history | **Dynamic array** (`vector`) | Events are only ever added at the end |

Prices are stored as whole cents (`50.25` → `5025`), so there are no rounding errors.
Each structure has a Design Decision Record in `docs/`.

---

## Test

```
make test                     # 240 unit tests (every structure + every matching rule)
sh tests/run_app_tests.sh     # runs tests/scripts/*.txt and compares with the expected output
make sample                   # compares with the professor's sample output
```

**Memory check** (no leaks or memory errors):

```
sh tests/run_sanitizers.sh    # AddressSanitizer (Mac or Linux)
sh tests/run_valgrind.sh      # Valgrind (Linux machines without AddressSanitizer)
```

The clean results are saved in `logs/`.

---

## Benchmarks

```
sh bench/make_workloads.sh    # makes the W1, W2, W3 workloads (seed 42)
sh bench/run_benchmarks.sh    # runs every benchmark and draws the plots (a few minutes)
```

| Workload | What it is |
| --- | --- |
| W1 | Realistic: prices stay near a middle price, with some cancels |
| W2 | Prices only rise — the worst case for an unbalanced tree |
| W3 | Many cancels |

Each is generated at 1,000 · 10,000 · 100,000 · 1,000,000 commands, always with **seed 42**,
so anyone can rebuild the exact same files. The workload files are not in the repo (they are
large); `results/workloads.csv` lists each one with a checksum.

Results go in `results/` (CSV files) and `results/plots/` (the M1–M5 plots). Plots need
matplotlib; on a Mac, install it in a virtual environment:

```
python3 -m venv .venv && source .venv/bin/activate && python -m pip install matplotlib
```

---

## Demo

```
bash demo/run_demo.sh         # the in-class demo: press Enter to go step by step
bash demo/run_lab.sh          # the second live swap (main vs hash), for lab
```

---

## Folders

| Folder | Contents |
| --- | --- |
| `include/team/` | our code: the data structures, the order book, and command handling |
| `src/main.cpp` | reads the flags and starts the app |
| `tests/` | unit tests, app test scripts, and the memory-check scripts |
| `bench/` | benchmark program and scripts |
| `results/` | benchmark data and plots |
| `logs/` | memory-check output |
| `docs/` | output format, DDRs, roles, and schedule |
| `demo/` | the demo script and how to run it |
