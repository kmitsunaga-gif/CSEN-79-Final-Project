# DDR: Map (implemented as AVL vs plain BST)
Implemented by: Isha Goyalia

## 1. Requirement
Matching needs the best price on each side quickly, BOOK needs the top N levels
in order, and resting an order needs to find or add its level. Levels are
removed when they empty. The tree must not slow down as the book grows.

## 2. Operations and frequency (from gen_orderbook: 1000 users, seed 42)
Mix: about 1% BOOK/HISTORY queries, about 3% of orders are MARKET, the rest
limit orders. Cancels are 30% (W1), 10% (W2), 90% (W3), but a cancel is only
issued when something is resting so in reality it could be lower.
Per limit order: 1 best-level lookup on the opposite side, then a find, and
sometimes an insert, on its own side. Per emptied level: 1 erase. BOOK walks
the first N levels. Roughly 2 tree operations per command; there are more lookups than
inserts and erases.

Size of the tree (k = resting levels on a side):
- W1: a few hundred distinct prices per run, so k is about 100-300.
- W2, bids: about N/10 levels (1 cent of mid per 10 commands), inserted in
  nearly ascending order. Asks: a few hundred, random order.
- W3: 90% cancels requested, about 47.5% realized (47,496 of 100,000 at seed 42),
  because a cancel only happens when a cancellable order is resting. Orders not
  added to the cancel list stay on the book, so k is probably tens of levels.

## 3. Candidates
A. AVL tree (self-balancing)
B. Plain BST (unbalanced)

## 4. Prediction (written before measuring)
Big-O per lookup, insert and erase:
- AVL: O(log k) worst case, height at most 1.44 log2(k).
- Plain BST: O(log k) on random order, worst case O(k) on sorted order (it becomes a chain & degrades to a linked list).

Expected comparisons per bid-side operation:
| Workload | k | AVL | Plain BST | Ratio between BST and AVL |
|----------|---|-----|-----------|-------|
| W1       | ~200 | ~8 | ~11-14 | 1.3-2x |
| W2, N=1k | ~100 | ~7 | ~50 | ~7x |
| W2, N=10k | ~1,000 | ~10 | ~500 | ~50x |
| W2, N=100k | ~10,000 | ~13 | ~5,000 | ~400x |
| W2, N=1M | ~100,000 | ~17 | ~50,000 | ~3,000x |
| W3 | ~1-10 | ~2-3 | ~2-3 | ~1x |

For W2, BST comparisons are about k/2 because: new levels land at the far end of a
chain, and every sell checks the best bid at that same end. The average depth
over the run is half the final k.
Rotations (AVL only): about one per new level in W2 since prices are sorted, almost none in W1.
Expected whole-app time: For W2 at 100k, plain BST is about 10-30x slower. W1 is within
1.0-1.3x. W3 is about the same. At N = 1M on W2 the BST needs on the order of
10^10 steps and may take several minutes.
M4 worst case: W2 (sorted prices -- will cause BST to develop a long chain, and will need more rotations for AVL).
M5: node size is identical in both variants (the BST still carries the unused height field), so no significant memory difference is expected.

## 5. Measurement  

M1 (Operation counts at N = 100,000, --impl=main): Average comparisons per command are BUY 119 / SELL 122 / MARKET BUY 182 / MARKET SELL 183 / CANCEL 45 / BOOK 135 / HISTORY 14 on W1; 127 / 119 / 192 / 181 / 53 / 199 / 14 on W2; and 108 / 108 / 138 / 138 / 49 / 3 / 14 on W3.   

M2 (Scaling, N = 1 thousand -> 1 million): On W2, main (AVL) comparisons grow slowly from ~90 at 1K to ~140 at 1M per command (confirming O(log n) scaling), while bst comparisons surge from ~100 at 1K to ~2,200 at 100K. Across all workloads, time per command rises at 1M as data exceeds fast cache.   
\
M3 (Alternatives at N = 100,000, time per command):W1 realistic: main 1,000 ns, alt 869 ns, bst 1,125 ns, hash 759 ns.W2 prices only rise: main 733 ns, alt 647 ns, bst 35,014 ns, hash 555 ns.W3 cancel-heavy: main 470 ns, alt 405 ns, bst 468 ns, hash 370 ns.

M4 (Worst case — W2 rising prices): At N = 100,000, bst degenerates into a near-chain and takes 35,014 ns per command vs. 733 ns for main (~48× slower in time and ~20× more comparisons). main performs ~9,700 rotations on W2 at 100K to stay balanced, and bst at 1M was skipped because its ~14× per-10×-scale slowdown would require ~6–8 minutes per run (~35–50 minutes for 6 runs).   

M5 (Memory at N = 100,000): Live heap bytes per stored order are 261 (main), 259 (alt), 261 (bst), and 255 (hash) on W1; 240 / 240 / 240 / 239 on W2; and 243 / 240 / 243 / 239 on W3.  

## 6. Verdict  

We chose to keep the self-balancing AVL tree (--impl=main) for price levels. The W2 worst-case gap was even steeper than the initial 10–30× whole-app estimate—plain BST was ~48× slower at N = 100,000 due to both extra comparisons and poor memory locality along a skewed chain, while AVL rotations (~9,700 at 100K on W2) kept latency bounded. On W1 and W3, plain BST stayed close to the AVL tree because price movement prevented severe skew, and memory per order was more or less identical across all variants (~239–261 bytes). Finally, alt (~10–15% faster than main) and hash (~10–25% faster) outperformed main on speed due to O(1) ID index lookups. This confirms that using a self-balancing AVL tree is the right design for the map, which has so many uses throughout this project.
