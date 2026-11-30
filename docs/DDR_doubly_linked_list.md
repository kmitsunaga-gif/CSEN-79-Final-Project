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

## 5. Measurement 

M1 (Operation counts at N = 100,000, --impl=main): CANCEL averages 45 comparisons on W1, 53 on W2, and 49 on W3—consistent with locating the order by ID and unlinking the node in O(1) without scanning the price level. BOOK averages 135 comparisons on W1 and 199 on W2, but drops to 3 on W3 where cancellations leave the book mostly empty.   

M2 (Scaling, N = 1 thousand -> 1 million): On W3 (cancel-heavy), per-command time moves from 370–470 ns at N = 100,000 to ~680–960 ns at N = 1 million as working sets grow beyond fast cache.   

M3 (Alternatives at N = 100,000): End-to-end median time per command is 1,000 ns (main) vs. 869 ns (alt) on W1, 733 ns vs. 647 ns on W2, and 470 ns vs. 405 ns on W3.

M4 (Worst case): Deep single-price queues under heavy CANCEL and FIFO pop_front() matching punish contiguous vector<Order*> shifts and singly linked predecessor searches, whereas doubly_linked_list<Order*> unlinks via the stored iterator in O(1) without invalidating other iterators in idOrderMap.

M5 (Memory at N = 100,000): Overall live heap footprint per stored order is nearly identical between main and alt: 261 vs. 259 bytes/order (W1), 240 vs. 240 bytes/order (W2), and 243 vs. 240 bytes/order (W3).   

## 6. Verdict

We chose to keep doubly_linked_list<Order*> (OrderList) as the per-price-level queue structure. The prediction holds on the core trade-off: storing OrderList::iterator in idOrderMap makes arbitrary cancellations O(1) without shifting elements or invalidating iterators, and total heap per order stays virtually tied with alt. At the same time, alt is slightly faster end-to-end on W1–W3, reflecting the expected pointer-chasing cost of linked nodes during traversal versus contiguous memory layouts—an acceptable trade-off for guaranteed O(1) FIFO pops and arbitrary-order cancels.   
