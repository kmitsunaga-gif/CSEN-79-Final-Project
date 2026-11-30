# DDR: Vector - Dynamic Array
Implemented by: Kimi Mitsunaga

## 1. Requirement

Tracking any given user’s order history is a desired functionality of the app. So seeing the history in chronological order ( seeing place, fill, and unfilled orders ), the book would need a linear, memory friendly container, for looking through the history and temporary buffers without per-node heap overhead. We found that a vector data structure fulfilled that role quite well for our app.

## 2. Operations and frequency (from gen_orderbook: 1000 users, seed 42)

-) push_back()
    Occurs whenever a limit/market order is placed or a fill/unfill event is recorded in a user's history log. In a typical session (like W1 realistic with ~30% cancels and ~3% market orders), new orders arrive across ~70% of non-query steps and generate history entries on placements and trades.
-) insert_element()/ erase_element()
    Rare in user order histories and sequential buffers, because history events are appended chronologically rather than deleted from the middle.
-) sequential iteration / tail slice
    Occurs on HISTORY <user> (reads full history) and HISTORY <user> <n> (reads the last n events). In gen_orderbook scripts with queries enabled, BOOK and HISTORY together make up roughly 1% of commands, while full-book sweeps (MARKET orders, ~3% of commands) can trigger multiple FILL entries.

## 3. Candidates
  custom_vector (CSEN79_StockBook_team7::vector<T> in vector.h): Hand-built dynamic array managing a contiguous heap buffer (data_, size_, capacity_) with geometric growth (doubling/growth factor) and kit::Counters instrumentation (allocations, moves, resizes).

  std::vector<T> (<vector>): Standard library contiguous dynamic array with geometric capacity growth and highly optimized standard allocator/move/copy routines.

## 4. Prediction (written before measuring)

  Big-O per operation:push_back: Amortized O(1) time for both custom_vector and std::vector; worst-case O(n) on reallocation when copying/moving n elements.Random/indexed access (operator[]) and sequential scan (HISTORY): O(1) per element access, O(n) to scan n history entries.Mid-array insert/erase: O(n) shift cost for both (not a primary path for append-only history).

  Expected ratio at N = 100,000:Because both candidates share the same asymptotic complexity—amortized O(1) append and O(n) linear scan—their time ratio at N = 100,000 should stay close to ~1.0× (within a small constant factor, roughly 0.9x–1.3x depending on growth factor, move semantics, and compiler -O2 inlining). In your earlier vector_bench.csv sample (n = 100, 1000, 10000), custom_vector ran at 458 ns, 2791 ns, and 25333 ns vs. std_vector at 500 ns, 2916 ns, and 26125 ns (~0.92x–0.97x in that run).

## 5. Measurement 

M1 (Operation counts — HISTORY / combined run at N = 100,000): In the combined --impl=main benchmark, HISTORY averages 14 key comparisons per command across W1, W2, and W3 (a single lookup by user name followed by linear scan of that user's entries).

M2 (Scaling, N = 1 thousand -> 1 million): Across W1 and W3, per-command cost increases at N = 1 million reaching roughly 2,200–3,000 ns per command on W1 and ~680–960 ns on W3—reflecting growing working-set size and cache pressure as history logs and other structures expand.   

M3 (Alternatives at N = 100,000, --impl=main vs. --impl=alt): End-to-end time per command is 1,000 ns (main) vs. 869 ns (alt, STL) on W1, 733 ns vs. 647 ns on W2, and 470 ns vs. 405 ns on W3.

M4 (Worst case): Append-heavy and long-history workloads or repeated reallocations when capacity is not reserved in advance trigger copy/move bursts during growth, though total work remains linear in the number of appended/scanned entries.   

M5 (Memory at N = 100,000): Total live heap memory across the book (orders, price levels, ID index, and history entries) is 261 bytes/order (main) vs. 259 bytes/order (alt) on W1, 240 vs. 240 bytes/order on W2, and 243 vs. 240 bytes/order on W3—showing that most heap bytes come from orders and history entries rather than container overhead.   

## 6. Verdict

We chose to keep use a vector for user order histories and temporary/sequential buffers. As predicted, contiguous storage avoids per-node heap allocation overhead and keeps HISTORY scans cache-friendly while preserving amortized O(1) appends. In the whole-app comparison, alt (STL) edges out main by roughly 10–15% across W1–W3, which aligns with the expectation that standard library routines/allocators are tightly tuned and that handmade vector sits within a small constant factor of std::vector while giving us full counter visibility (kit::Counters).   
