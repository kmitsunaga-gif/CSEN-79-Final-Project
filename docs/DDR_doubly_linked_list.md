# Design Decision Record: `doubly_linked_list<T>` (Price-Level FIFO List)
Implemented by: Emily Chen / Nuo Chen

*Used in `stock_book.h` as `OrderList = doubly_linked_list<Order*>`*

## 1. Requirement
At each active price level in the buy and sell books, resting limit orders must execute in strict price-time priority (since the oldest resting order fills first):
> *"The engine matches it against the best opposite orders, oldest first at each price, and rests any leftover on the book."*

Additionally, traders must be able to cancel any resting order by ID immediately without scanning through other orders at that price level:
> *"Cancelling any order by ID must be fast no matter where the order sits in the book."*

Finally, `BOOK` queries must aggregate remaining shares and active order counts at the top $N$ price levels:
> *"BOOK [depth] prints up to depth lines ASK `<price>` `<total qty>` `<order count>`, best (lowest) first, then up to depth lines BID ..., best (highest) first, then END. Default depth is 5."*

## 2. Operations and Frequency
In `stock_book.h`, `OrderList` (`doubly_linked_list<Order*>`) is stored as the mapped value inside `buyBook` and `sellBook` (one list per active price level). Across the commands (`BUY`, `SELL`, `MARKET`, `CANCEL`, `BOOK`):
* **Enqueue resting order (`push_back()`) — ~35%:** Appends leftover limit order shares to the tail of the price-level `orderList` when an incoming limit order does not immediately fill.
* **Peek & dequeue oldest order (`front()`, `pop_front()`) — ~35%:** Inspects the front of the best price-level `orderList` during matching (`buyLimit`, `sellLimit`, `buyMarket`, `sellMarket`) and removes it once a resting order is completely filled (`isFilled()` is true).
* **Cancel arbitrary resting order (`erase(iterator)`, `empty()`) — ~25%:** Unlinks a specific node in `orderList` directly via an iterator stored in `idOrderMap` (as `std::optional<OrderList::iterator>`) when `cancelOrder()` is called. The `orderList`'s destructor is called if `orderList->empty()` returns true after popping the filled resting order.
* **Traversal (`begin()`, `end()`, `size()`) — ~5%:** Iterates across a single price level during `bookPrint` to sum `get_shares()` and retrieve the order count in the price level by `orderList->size()`.

## 3. Candidates
1. **Hand-built `doubly_linked_list<Order*>` (Chosen):** Maintains `head_ptr`, `tail_ptr`, `count`, and nodes with both `prev_link` and `next_link` pointers, paired with bidirectional iterators.
2. **Dynamic array / `vector<Order*>` (Alternative A):** Stores `Order*` contiguously in memory, appending to the back and shifting elements on front removal or middle cancellation.
3. **Singly linked list / `singly_linked_list<Order*>` with tail pointer (Alternative B):** Maintains `head_ptr` and `tail_ptr` with forward-only `next_link` pointers.

## 4. Prediction
Let $K$ be the number of resting orders at a single price level (up to $K = N = 100,000$ in a single-price-cluster worst case):

| Operation | `doubly_linked_list` | `vector` (Contiguous Array) | `singly_linked_list` (with tail) |
| :--- | :--- | :--- | :--- |
| **`push_back`** | $O(1)$ | $O(1)$ amortized | $O(1)$ |
| **`front` / `pop_front`** | $O(1)$ | $O(1)$ / $O(K)$ if shift | $O(1)$ |
| **`erase(it)` (Cancel)** | $O(1)$ (no iterator invalidation) | $O(K)$ (shifts + invalidates iterators) | $O(K)$ (must find predecessor) |
| **`bookPrint` scan** | $O(K)$ (pointer chasing) | $O(K)$ (cache-contiguous) | $O(K)$ (pointer chasing) |

**Expected Ratio at $N = 100,000$:** Under W1 (prices clustered near mid-price, 30% cancels) where a heavily traded price level holds $K \approx 10,000$ orders, `vector::pop_front()` and `vector::erase()` perform $\approx K/2 = 5,000$ pointer shifts per removal (plus invalidate iterators stored in `idOrderMap`), whereas `doubly_linked_list` performs 1 node unlink (`nodesVisited = 1`) regardless of $K$. We predict `doubly_linked_list` will execute $\sim 1,000\times\text{--}5,000\times$ fewer element moves/visits on cancel- and match-heavy workloads at $N = 100,000$ when price levels are deep, while paying a higher per-node memory and cache-miss overhead during `BOOK` scans.
