// Stress test for the order book: thousands of random orders, market orders, cancels and BOOK
// calls (fixed seed, so every run is the same). A small model tracks every resting order from
// the book's own output and checks each line against the rules in docs/OUTPUT_FORMAT.md:
//   - a trade is against the best opposite price, and the oldest order at that price
//   - a trade happens at the resting order's price, for no more shares than rest there
//   - CANCELLED reports the remaining shares; ERROR unknown order only for non-resting ids
//   - BOOK matches the model: sorted levels, correct totals and counts, never crossed
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "stock_book.h"

using namespace CSEN79_StockBook_team7;

// Runs on both the STL version and the hand-built version (AvlMap, doubly_linked_list, vector).
#define STRESS_BOOK_TYPES stock_book<StdTraits>, stock_book<HandBuiltTraits>

namespace {

struct Lcg {
    unsigned long long state;
    explicit Lcg(unsigned long long seed) : state(seed) {}
    long long next(long long bound) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<long long>((state >> 33) % static_cast<unsigned long long>(bound));
    }
};

template <typename F>
std::string run_and_capture(F f) {
    std::ostringstream out;
    std::streambuf* old_buf = std::cout.rdbuf(out.rdbuf());
    std::ios::fmtflags old_flags = std::cout.flags();
    std::streamsize old_precision = std::cout.precision();
    std::cout << std::fixed << std::setprecision(2);
    f();
    std::cout.rdbuf(old_buf);
    std::cout.flags(old_flags);
    std::cout.precision(old_precision);
    return out.str();
}

long long to_cents(const std::string& price) {
    return static_cast<long long>(std::stod(price) * 100.0 + 0.5);
}

// What the model knows about one resting order.
struct Resting {
    bool buy;
    long long cents;
    long long qty;
    long long seq;        // arrival order, for "oldest first" at a price
};

struct Model {
    std::map<long long, Resting> resting;   // id -> order
    long long next_seq = 0;

    // The best resting order on one side: best price, then oldest. Returns its id, or 0.
    long long best(bool buy_side) const {
        long long best_id = 0;
        const Resting* b = nullptr;
        for (const auto& kv : resting) {
            const Resting& r = kv.second;
            if (r.buy != buy_side) continue;
            bool better = b == nullptr ||
                          (buy_side ? r.cents > b->cents : r.cents < b->cents) ||
                          (r.cents == b->cents && r.seq < b->seq);
            if (better) { b = &r; best_id = kv.first; }
        }
        return best_id;
    }

    // Applies the output of one BUY/SELL/MARKET command, checking every line.
    void apply_order(const std::string& out, long long id, bool buy, long long limit_cents,
                     bool market, long long qty) {
        std::istringstream lines(out);
        std::string line;
        long long left = qty;
        while (std::getline(lines, line)) {
            std::istringstream w(line);
            std::string word;
            w >> word;
            if (word == "TRADE") {
                long long buy_id, sell_id, q;
                std::string price;
                w >> buy_id >> sell_id >> q >> price;
                long long other = buy ? sell_id : buy_id;
                REQUIRE((buy ? buy_id : sell_id) == id);               // incoming id on its own side
                REQUIRE(other == best(!buy));                          // best price, oldest first
                Resting& r = resting.at(other);
                REQUIRE(to_cents(price) == r.cents);                   // at the resting price
                if (!market) REQUIRE((buy ? r.cents <= limit_cents : r.cents >= limit_cents));
                REQUIRE(q > 0);
                REQUIRE(q <= r.qty);
                REQUIRE(q <= left);
                r.qty -= q;
                left -= q;
                if (r.qty == 0) resting.erase(other);
            } else if (word == "REST") {
                long long rid, q;
                std::string price;
                w >> rid >> q >> price;
                REQUIRE(!market);                                      // market orders never rest
                REQUIRE(rid == id);
                REQUIRE(q == left);
                REQUIRE(to_cents(price) == limit_cents);
                resting[id] = Resting{buy, limit_cents, q, next_seq++};
                left = 0;
            } else if (word == "UNFILLED") {
                long long uid, q;
                w >> uid >> q;
                REQUIRE(market);
                REQUIRE(uid == id);
                REQUIRE(q == left);
                REQUIRE(q > 0);
                REQUIRE(best(!buy) == 0);                              // only when that side ran out
                left = 0;
            } else {
                FAIL("unexpected line: " << line);
            }
        }
        REQUIRE(left == 0);                                            // every share accounted for
        if (!market && resting.count(id) == 0) {
            // fully filled: it must not have been able to rest
        }
    }

    // Checks BOOK output: levels sorted, never crossed, totals and counts match the model.
    void check_book(const std::string& out) const {
        std::map<long long, std::pair<long long, long long>> asks, bids;   // cents -> (qty, count)
        for (const auto& kv : resting) {
            auto& level = kv.second.buy ? bids[kv.second.cents] : asks[kv.second.cents];
            level.first += kv.second.qty;
            level.second += 1;
        }
        std::ostringstream expected;
        expected << std::fixed << std::setprecision(2);
        for (const auto& kv : asks)
            expected << "ASK " << kv.first / 100.0 << " " << kv.second.first << " " << kv.second.second << "\n";
        for (auto it = bids.rbegin(); it != bids.rend(); ++it)
            expected << "BID " << it->first / 100.0 << " " << it->second.first << " " << it->second.second << "\n";
        expected << "END\n";
        REQUIRE(out == expected.str());
        if (!asks.empty() && !bids.empty()) REQUIRE(asks.begin()->first > bids.rbegin()->first);
    }
};

}  // namespace

TEST_CASE_TEMPLATE("stress: 20,000 random commands follow the matching rules", Book, STRESS_BOOK_TYPES) {
    Book book;
    Model model;
    Lcg rng(2026);
    long long next_id = 1;
    std::vector<long long> ids;                  // every id used so far

    for (int step = 1; step <= 20000; ++step) {
        long long kind = rng.next(100);
        if (kind < 60) {                                                    // limit order
            bool buy = rng.next(2) == 0;
            long long cents = 9950 + rng.next(101);                         // 99.50 .. 100.50
            long long qty = 1 + rng.next(100);
            long long id = next_id++;
            ids.push_back(id);
            std::string out = run_and_capture([&] {
                if (buy) book.buyLimit("u" + std::to_string(rng.next(50)), id, qty, cents, step);
                else     book.sellLimit("u" + std::to_string(rng.next(50)), id, qty, cents, step);
            });
            model.apply_order(out, id, buy, cents, false, qty);
        } else if (kind < 65) {                                             // market order
            bool buy = rng.next(2) == 0;
            long long qty = 1 + rng.next(300);
            long long id = next_id++;
            ids.push_back(id);
            std::string out = run_and_capture([&] {
                if (buy) book.buyMarket("m", id, qty, step);
                else     book.sellMarket("m", id, qty, step);
            });
            model.apply_order(out, id, buy, 0, true, qty);
        } else if (kind < 90 && !ids.empty()) {                             // cancel any used id
            long long id = ids[static_cast<std::size_t>(rng.next(static_cast<long long>(ids.size())))];
            std::string out = run_and_capture([&] { book.cancelOrder(id, step); });
            auto it = model.resting.find(id);
            if (it != model.resting.end()) {
                REQUIRE(out == "CANCELLED " + std::to_string(id) + " " + std::to_string(it->second.qty) + "\n");
                model.resting.erase(it);
            } else {
                REQUIRE(out == "ERROR unknown order " + std::to_string(id) + "\n");
            }
        } else if (kind < 93 && !ids.empty()) {                             // reuse an id
            long long id = ids[static_cast<std::size_t>(rng.next(static_cast<long long>(ids.size())))];
            std::string out = run_and_capture([&] { book.buyLimit("dup", id, 5, 100, step); });
            REQUIRE(out == "ERROR duplicate id " + std::to_string(id) + "\n");
        } else {                                                            // full BOOK
            model.check_book(run_and_capture([&] { book.bookPrint(100000); }));
        }
    }
    model.check_book(run_and_capture([&] { book.bookPrint(100000); }));
}
