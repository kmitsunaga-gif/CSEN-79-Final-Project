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

## 5. Measurement  [fill in after benchmarks]
## 6. Verdict  [fill in after benchmarks]