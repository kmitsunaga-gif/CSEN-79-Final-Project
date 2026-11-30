// Tests for CSEN79_StockBook::doubly_linked_list (src/doubly_linked_list.h), the hand-built
// linear structure: the FIFO line of orders at one price level.
// Covers the PDF's required edge cases (empty, one element, duplicates, removing the first,
// last and only element), FIFO order, erase(iterator) (the O(1) unlink CANCEL uses),
// iterators (including -- from end()), copying, memory, and the kit::Counters counters.
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#include "doctest/doctest.h"
#include "doubly_linked_list.h"
#include "order.h"

using CSEN79_StockBook_team7::doubly_linked_list;
using CSEN79_StockBook_team7::Order;

namespace {

using List = doubly_linked_list<int>;

// Counts how many copies of itself exist, to check every node is freed.
struct TrackedItem {
    static int live;
    int value;
    TrackedItem(int v = 0) : value(v) { ++live; }
    TrackedItem(const TrackedItem& o) : value(o.value) { ++live; }
    TrackedItem& operator=(const TrackedItem& o) { value = o.value; return *this; }
    ~TrackedItem() { --live; }
    bool operator==(const TrackedItem& o) const { return value == o.value; }
};
int TrackedItem::live = 0;

// Copies the list front to back into out; returns how many.
int contents(const List& l, int* out) {
    int n = 0;
    for (auto it = l.begin(); it != l.end(); ++it) out[n++] = *it;
    return n;
}

// Checks the list's links from the outside, using only its public functions:
//  - walking forward (next links) from begin() visits size() nodes and stops at end(),
//    so the tail's next is nullptr
//  - walking backward (prev links) from end() starts at the tail and stops after size()
//    nodes, so the head's prev is nullptr
//  - both walks see the same values in opposite order, so every prev matches its next
// A broken prev/next link, a stale head or tail, or a wrong count makes this false.
template <class L>
bool links_ok(const L& l) {
    std::vector<typename L::const_iterator> forward;
    for (auto it = l.begin(); it != l.end(); ++it) {
        forward.push_back(it);
        if (forward.size() > l.size()) return false;        // next links never reach the end
    }
    if (forward.size() != l.size()) return false;
    std::size_t i = forward.size();
    auto it = l.end();
    while (true) {
        --it;                                                // first step: end() -> tail
        if (it == l.end()) break;                            // stepped past the head (prev == nullptr)
        if (i == 0) return false;                            // more nodes backward than forward
        --i;
        if (!(it == forward[i])) return false;               // prev link disagrees with next link
    }
    return i == 0;                                           // reached every node going backward
}

// Finds the first node holding v and erases it. Returns false if v isn't in the list.
// (The search is only for these tests: the order book keeps each order's iterator in its
// ID map, so CANCEL calls erase directly without searching.)
template <class L, class T>
bool remove_value(L& l, const T& v) {
    for (auto it = l.begin(); it != l.end(); ++it) {
        if (*it == v) {
            l.erase(it);
            return true;
        }
    }
    return false;
}

List make_list(int count) {           // 1, 2, ..., count
    List l;
    for (int i = 1; i <= count; ++i) l.push_back(i);
    return l;
}

}  // namespace

// ---------- empty list ----------

TEST_CASE("list: a new list is empty") {
    List l;
    CHECK(l.empty());
    CHECK(l.size() == 0);
    CHECK(l.begin() == l.end());
    CHECK_FALSE(remove_value(l, 5));
}

TEST_CASE("list: clear on an empty list is safe, twice") {
    List l;
    l.clear();
    l.clear();
    CHECK(l.empty());
}

// ---------- one element ----------

TEST_CASE("list: one element") {
    List l;
    l.push_back(7);
    CHECK_FALSE(l.empty());
    CHECK(l.size() == 1);
    CHECK(l.front() == 7);
    CHECK(*l.begin() == 7);
}

TEST_CASE("list: the one-value constructor") {
    List l(9);
    CHECK(l.size() == 1);
    CHECK(l.front() == 9);
}

TEST_CASE("list: pop_front of the only element empties it") {
    List l;
    l.push_back(7);
    l.pop_front();
    CHECK(l.empty());
    CHECK(l.size() == 0);
    CHECK(l.begin() == l.end());
    l.push_back(8);                         // usable again: head and tail were reset
    CHECK(l.front() == 8);
    CHECK(l.size() == 1);
}

TEST_CASE("list: remove the only element empties it") {
    List l;
    l.push_back(7);
    CHECK(remove_value(l, 7));
    CHECK(l.empty());
    l.push_back(8);
    CHECK(l.front() == 8);
}

// ---------- FIFO order (the time priority at a price level) ----------

TEST_CASE("list: push_back adds at the back, front is the oldest") {
    List l = make_list(3);
    CHECK(l.front() == 1);
    int got[3];
    REQUIRE(contents(l, got) == 3);
    CHECK(got[0] == 1);
    CHECK(got[1] == 2);
    CHECK(got[2] == 3);
}

TEST_CASE("list: pop_front removes the oldest first") {
    List l = make_list(3);
    l.pop_front();
    CHECK(l.front() == 2);
    CHECK(l.size() == 2);
    l.pop_front();
    CHECK(l.front() == 3);
    l.pop_front();
    CHECK(l.empty());
}

TEST_CASE("list: interleaved push_back and pop_front keep FIFO order") {
    List l;
    l.push_back(1);
    l.push_back(2);
    l.pop_front();                          // 1 leaves
    l.push_back(3);
    CHECK(l.front() == 2);
    l.pop_front();
    CHECK(l.front() == 3);
}

TEST_CASE("list: many elements") {
    List l;
    for (int i = 0; i < 10000; ++i) l.push_back(i);
    CHECK(l.size() == 10000);
    for (int i = 0; i < 10000; ++i) {
        REQUIRE(l.front() == i);
        l.pop_front();
    }
    CHECK(l.empty());
}

TEST_CASE("list: front can be changed in place") {
    List l = make_list(2);
    l.front() = 100;
    CHECK(*l.begin() == 100);
}

// ---------- remove: first, middle, last, missing, duplicates ----------

TEST_CASE("list: remove") {
    List l = make_list(4);                  // 1 2 3 4
    int got[4];

    SUBCASE("the first element") {
        CHECK(remove_value(l, 1));
        REQUIRE(contents(l, got) == 3);
        CHECK(got[0] == 2);
        CHECK(l.front() == 2);
    }
    SUBCASE("a middle element keeps the others in order") {
        CHECK(remove_value(l, 3));
        REQUIRE(contents(l, got) == 3);
        CHECK(got[0] == 1);
        CHECK(got[1] == 2);
        CHECK(got[2] == 4);
    }
    SUBCASE("the last element, then push_back links to the new tail") {
        CHECK(remove_value(l, 4));
        l.push_back(5);
        REQUIRE(contents(l, got) == 4);
        CHECK(got[2] == 3);
        CHECK(got[3] == 5);
    }
    SUBCASE("a value that is not there") {
        CHECK_FALSE(remove_value(l, 99));
        CHECK(l.size() == 4);
    }
    SUBCASE("every element, from the back") {
        for (int v = 4; v >= 1; --v) CHECK(remove_value(l, v));
        CHECK(l.empty());
    }

    CHECK(links_ok(l));                     // runs after every subcase
}

TEST_CASE("list: remove takes only the first of duplicate values") {
    List l;
    l.push_back(7);
    l.push_back(8);
    l.push_back(7);
    CHECK(remove_value(l, 7));
    int got[2];
    REQUIRE(contents(l, got) == 2);
    CHECK(got[0] == 8);
    CHECK(got[1] == 7);
}

TEST_CASE("list: size follows push, pop and remove") {
    List l = make_list(5);
    l.pop_front();
    remove_value(l, 3);
    remove_value(l, 99);                           // not there: size unchanged
    CHECK(l.size() == 3);
}

TEST_CASE("list: holds Order* and removes by pointer, as a price level does") {
    Order a(1, 5000, 100, "ann");
    Order b(2, 5000, 200, "bob");
    Order c(3, 5000, 150, "carol");
    doubly_linked_list<Order*> level;
    level.push_back(&a);
    level.push_back(&b);
    level.push_back(&c);
    CHECK(remove_value(level, &b));                // cancel the middle order
    CHECK(level.front() == &a);             // oldest is still first
    level.pop_front();                      // a fills
    CHECK(level.front() == &c);
    CHECK(level.size() == 1);
}

TEST_CASE("list: links stay correct after every kind of change") {
    List l;
    CHECK(links_ok(l));                     // empty
    l.push_back(1);
    CHECK(links_ok(l));                     // one node: it is both head and tail
    for (int v = 2; v <= 6; ++v) l.push_back(v);
    CHECK(links_ok(l));                     // 1 2 3 4 5 6
    remove_value(l, 1);
    CHECK(links_ok(l));                     // head removed
    remove_value(l, 6);
    CHECK(links_ok(l));                     // tail removed
    remove_value(l, 4);
    CHECK(links_ok(l));                     // middle removed: 2 3 5
    l.pop_front();
    CHECK(links_ok(l));                     // 3 5
    l.push_back(7);
    CHECK(links_ok(l));                     // push after removals: 3 5 7
    remove_value(l, 5);
    remove_value(l, 3);
    CHECK(links_ok(l));                     // only 7 left
    remove_value(l, 7);
    CHECK(links_ok(l));                     // only element removed: empty again
    CHECK(l.begin() == l.end());
    l.push_back(8);
    CHECK(links_ok(l));                     // head and tail were reset correctly
}

TEST_CASE("list: seller A cancels while seller B waits behind: B becomes the head") {
    // Two sell orders at $5.00 in one price level. A came first, so A is at the head.
    Order a(1, 500, 100, "A");
    Order b(2, 500, 100, "B");
    doubly_linked_list<Order*> level;
    level.push_back(&a);
    level.push_back(&b);

    CHECK(remove_value(level, &a));                // CANCEL 1: remove the head
    CHECK(level.front() == &b);             // B is now first in line
    CHECK(level.size() == 1);
    CHECK(links_ok(level));                 // B is head and tail; its prev and next are nullptr

    Order c(3, 500, 50, "C");
    level.push_back(&c);                    // a new seller joins behind B
    CHECK(links_ok(level));
    auto last = level.end();
    --last;
    CHECK(*last == &c);                     // the tail is C, reached through the prev links
}

// ---------- erase(iterator): the O(1) unlink used by CANCEL ----------

TEST_CASE("list: erase returns the next position, or end() after the last element") {
    List l = make_list(3);
    auto it = l.begin();                     // 1
    it = l.erase(it);
    CHECK(*it == 2);
    ++it;                                    // 3
    it = l.erase(it);
    CHECK(it == l.end());
    CHECK(l.size() == 1);
    CHECK(l.front() == 2);
    CHECK(links_ok(l));
}

TEST_CASE("list: erase the head, a middle node, the tail and the only node") {
    List l = make_list(4);                   // 1 2 3 4
    int got[4];
    SUBCASE("head") {
        l.erase(l.begin());
        REQUIRE(contents(l, got) == 3);
        CHECK(got[0] == 2);
    }
    SUBCASE("middle") {
        auto it = l.begin(); ++it; ++it;     // 3
        l.erase(it);
        REQUIRE(contents(l, got) == 3);
        CHECK(got[1] == 2);
        CHECK(got[2] == 4);
    }
    SUBCASE("tail, then push_back links to the new tail") {
        auto it = l.end(); --it;
        l.erase(it);
        l.push_back(5);
        REQUIRE(contents(l, got) == 4);
        CHECK(got[2] == 3);
        CHECK(got[3] == 5);
    }
    SUBCASE("every node, one at a time from the front") {
        while (!l.empty()) l.erase(l.begin());
        CHECK(l.size() == 0);
        CHECK(l.begin() == l.end());
        l.push_back(9);                      // usable again
        CHECK(l.front() == 9);
    }
    CHECK(links_ok(l));
}

TEST_CASE("list: an iterator saved when an order rests still works later (how CANCEL finds it)") {
    // The order book saves each order's iterator in its ID map when the order rests,
    // then other orders arrive and leave before the CANCEL comes.
    List l;
    l.push_back(10);
    l.push_back(20);
    auto saved = l.end(); --saved;           // iterator to 20, saved at insert time
    l.push_back(30);
    l.push_back(40);
    l.pop_front();                           // 10 fills
    auto last = l.end(); --last;
    l.erase(last);                           // 40 is cancelled
    CHECK(*saved == 20);                     // the saved iterator still points at 20
    l.erase(saved);                          // CANCEL 20 using the saved iterator
    REQUIRE(l.size() == 1);
    CHECK(l.front() == 30);
    CHECK(links_ok(l));
}

// ---------- iterators ----------

TEST_CASE("list: postfix ++ returns the old position") {
    List l = make_list(2);
    auto it = l.begin();
    auto old = it++;
    CHECK(*old == 1);
    CHECK(*it == 2);
}

TEST_CASE("list: values can be changed through an iterator") {
    List l = make_list(3);
    for (auto it = l.begin(); it != l.end(); ++it) *it *= 10;
    int got[3];
    REQUIRE(contents(l, got) == 3);
    CHECK(got[2] == 30);
}

TEST_CASE("list: -- from end() reaches the last element") {
    List l = make_list(3);
    auto it = l.end();
    --it;
    CHECK(*it == 3);
    --it;
    CHECK(*it == 2);
    auto old = it--;                        // postfix
    CHECK(*old == 2);
    CHECK(*it == 1);
}

TEST_CASE("list: -- from end() on a const list (const_iterator)") {
    List l = make_list(3);
    const List& c = l;
    auto it = c.end();
    --it;
    CHECK(*it == 3);
    auto old = it--;
    CHECK(*old == 3);
    CHECK(*it == 2);
}

TEST_CASE("list: -- from end() after removing the tail reaches the new tail") {
    List l = make_list(3);
    remove_value(l, 3);
    auto it = l.end();
    --it;
    CHECK(*it == 2);
}

TEST_CASE("list: iterator converts to const_iterator") {
    List l = make_list(3);
    List::const_iterator ci = l.begin();
    CHECK(*ci == 1);
    List::const_iterator ce = l.end();
    --ce;                                   // the converted end() still knows its list
    CHECK(*ce == 3);
}

TEST_CASE("list: a const list can be walked with const_iterator") {
    List l = make_list(4);
    const List& c = l;
    int sum = 0;
    for (auto it = c.begin(); it != c.end(); ++it) sum += *it;
    CHECK(sum == 10);
    CHECK(c.front() == 1);
}

// ---------- copying ----------

TEST_CASE("list: copy constructor makes an independent copy") {
    List a = make_list(3);
    List b(a);
    b.front() = 100;
    b.push_back(4);
    CHECK(a.front() == 1);
    CHECK(a.size() == 3);
    CHECK(b.size() == 4);
}

TEST_CASE("list: copying an empty list") {
    List a;
    List b(a);
    CHECK(b.empty());
}

TEST_CASE("list: assignment replaces the contents, including to itself") {
    List a = make_list(3);
    List b = make_list(5);
    b = a;
    CHECK(b.size() == 3);
    int got[3];
    REQUIRE(contents(b, got) == 3);
    CHECK(got[2] == 3);
    b.pop_front();
    CHECK(a.size() == 3);                   // independent

    List& same = a;
    a = same;                               // self-assignment keeps the data
    CHECK(a.size() == 3);
    CHECK(a.front() == 1);
}

// ---------- memory ----------

TEST_CASE("list: destructor, pop_front, remove and clear free every node") {
    TrackedItem::live = 0;
    {
        doubly_linked_list<TrackedItem> l;
        for (int i = 0; i < 10; ++i) l.push_back(TrackedItem(i));
        CHECK(TrackedItem::live == 10);
        l.pop_front();
        remove_value(l, TrackedItem(5));
        CHECK(TrackedItem::live == 8);
        l.clear();
        CHECK(TrackedItem::live == 0);
        for (int i = 0; i < 5; ++i) l.push_back(TrackedItem(i));
    }                                       // destructor frees the last 5
    CHECK(TrackedItem::live == 0);
}

// ---------- counters (kit::Counters) ----------
// The list's counters are static: every doubly_linked_list<int> shares one set, so STATS can
// report the total work of all price-level lists. Each test below resets them before measuring.
// deallocations is a structure-specific counter, kept in stats().extra["deallocations"]
template <typename L>
std::uint64_t deallocations(const L& l) {
    auto it = l.stats().extra.find("deallocations");
    return it == l.stats().extra.end() ? 0 : it->second;
}

TEST_CASE("list: counters count allocations and deallocations exactly") {
    List l;
    List::reset_stats();                    // shared counters: start from 0
    for (int i = 1; i <= 5; ++i) l.push_back(i);
    CHECK(l.stats().allocations == 5);
    l.pop_front();
    remove_value(l, 3);
    CHECK(deallocations(l) == 2);
    l.clear();                              // 3 left
    CHECK(deallocations(l) == 5);
}

TEST_CASE("list: erase visits exactly 1 node, wherever the element is (O(1))") {
    List l = make_list(5);
    auto first = l.begin();
    auto middle = l.begin(); ++middle; ++middle;          // the 3rd node
    auto last = l.end(); --last;

    l.reset_stats();
    l.erase(middle);
    CHECK(l.stats().visits == 1);
    CHECK(l.stats().comparisons == 0);               // no searching at all
    CHECK(deallocations(l) == 1);

    l.reset_stats();
    l.erase(last);
    CHECK(l.stats().visits == 1);

    l.reset_stats();
    l.erase(first);
    CHECK(l.stats().visits == 1);
    CHECK(l.size() == 2);
}

TEST_CASE("list: erasing from a long list costs the same as from a short one") {
    List small = make_list(3);
    List big = make_list(10000);
    auto s_last = small.end(); --s_last;
    auto b_last = big.end(); --b_last;
    List::reset_stats();                                 // shared counters: measure one at a time
    small.erase(s_last);
    auto small_visits = List::stats().visits;
    List::reset_stats();
    big.erase(b_last);                                   // the last of 10,000
    auto big_visits = List::stats().visits;
    CHECK(small_visits == 1);
    CHECK(big_visits == small_visits);
}

TEST_CASE("list: reset_stats sets every counter to 0") {
    List l = make_list(3);
    remove_value(l, 2);
    l.reset_stats();
    CHECK(l.stats().allocations == 0);
    CHECK(deallocations(l) == 0);
    CHECK(l.stats().visits == 0);
    CHECK(l.stats().comparisons == 0);
}
