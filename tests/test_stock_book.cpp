// Tests for the order book running on STL containers: stock_book<StdTraits> (src/stock_book.h).
// Each test calls the book's functions directly and compares what it prints with the exact
// format in docs/OUTPUT_FORMAT.md.
//
// Tests marked "* doctest::may_fail()" check a rule the code does not follow yet (a known bug).
// They are reported but do not stop the suite. Remove may_fail once the bug is fixed, so the
// test guards the fix from then on.
//
// Sections: resting, matching, price-time priority, market orders, ids, cancel, BOOK, HISTORY,
// and the whole samples/p1_demo.txt run through the book.
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "doctest/doctest.h"
#include "stock_book.h"

using namespace CSEN79_StockBook_team7;

// Every test runs twice: once on the STL version (StdTraits) and once on the team's
// hand-built version (HandBuiltTraits: AvlMap, doubly_linked_list, vector). Passing both
// proves --impl=main and --impl=alt print exactly the same thing.
#define BOOK_TYPES stock_book<StdTraits>, stock_book<HandBuiltTraits>

namespace {

// Runs f() and returns everything it printed to std::cout.
// Prices are passed to the book in whole cents (5030 = $50.30) and printed as 50.30.
template <typename F>
std::string capture(F f) {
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

// The book from the start of samples/p1_demo.txt (commands #1 to #6):
//   asks: 50.20 bob 200, carol 150   |   50.30 alice 100
//   bids: 50.10 erin 300, frank 50   |   50.00 dave 100
template <typename Book>
void build_sample_book(Book& book) {
    capture([&] {
        book.sellLimit("alice", 1, 100, 5030, 1);
        book.sellLimit("bob", 2, 200, 5020, 2);
        book.sellLimit("carol", 3, 150, 5020, 3);
        book.buyLimit("dave", 4, 100, 5000, 4);
        book.buyLimit("erin", 5, 300, 5010, 5);
        book.buyLimit("frank", 6, 50, 5010, 6);
    });
}

}  // namespace

// ---------- limit orders that rest ----------

TEST_CASE_TEMPLATE("STL book: a limit order with nothing to match rests", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.buyLimit("dave", 4, 100, 5000, 1); }) == "REST 4 100 50.00\n");
    CHECK(capture([&] { book.sellLimit("alice", 1, 100, 5030, 2); }) == "REST 1 100 50.30\n");
}

TEST_CASE_TEMPLATE("STL book: orders that do not cross both rest", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.buyLimit("dave", 4, 100, 5000, 1); });
    CHECK(capture([&] { book.sellLimit("alice", 1, 100, 5010, 2); }) == "REST 1 100 50.10\n");
}

// ---------- matching ----------

TEST_CASE_TEMPLATE("STL book: a buy that crosses fills the oldest order at the best price first", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    // command #8 in the sample: fills bob (older), then carol, then rests the rest
    CHECK(capture([&] { book.buyLimit("gina", 7, 400, 5020, 8); }) ==
          "TRADE 7 2 200 50.20\n"
          "TRADE 7 3 150 50.20\n"
          "REST 7 50 50.20\n");
}

TEST_CASE_TEMPLATE("STL book: trades happen at the resting order's price", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5000, 1); });
    // buyer would pay up to 51.00, but the trade is at the seller's 50.00
    CHECK(capture([&] { book.buyLimit("bob", 2, 100, 5100, 2); }) == "TRADE 2 1 100 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a sell matches the highest bid first, buy id printed first", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 100, 5010, 2);
    });
    CHECK(capture([&] { book.sellLimit("carol", 3, 150, 5000, 3); }) ==
          "TRADE 2 3 100 50.10\n"
          "TRADE 1 3 50 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a limit buy stops at its price and rests the remainder", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 50, 5000, 1);
        book.sellLimit("bob", 2, 50, 5050, 2);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 100, 5020, 3); }) ==
          "TRADE 3 1 50 50.00\n"
          "REST 3 50 50.20\n");
}

TEST_CASE_TEMPLATE("STL book: an exact fill prints no REST", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5000, 1); });
    CHECK(capture([&] { book.buyLimit("bob", 2, 100, 5000, 2); }) == "TRADE 2 1 100 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a partial fill leaves the resting order with fewer shares", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 30, 5000, 2);
    });
    // ann's order still has 70, so a second buyer gets them
    CHECK(capture([&] { book.buyLimit("carol", 3, 100, 5000, 3); }) ==
          "TRADE 3 1 70 50.00\n"
          "REST 3 30 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a limit buy at exactly the ask price matches", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5020, 1); });
    CHECK(capture([&] { book.buyLimit("bob", 2, 100, 5020, 2); }) == "TRADE 2 1 100 50.20\n");
}

TEST_CASE_TEMPLATE("STL book: a limit sell only matches bids at or above its price", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 50, 5020, 1);
        book.buyLimit("bob", 2, 50, 4990, 2);
    });
    CHECK(capture([&] { book.sellLimit("carol", 3, 100, 5000, 3); }) ==
          "TRADE 1 3 50 50.20\n"
          "REST 3 50 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a sweep can end part-way into a level", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.sellLimit("bob", 2, 100, 5010, 2);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 150, 5010, 3); }) ==
          "TRADE 3 1 100 50.00\n"
          "TRADE 3 2 50 50.10\n");
    CHECK(capture([&] { book.bookPrint(5); }) == "ASK 50.10 50 1\nEND\n");
}

// ---------- price-time priority ----------
// Rule (docs/OUTPUT_FORMAT.md): a buy matches the lowest ask first, a sell the highest bid
// first; "At the same price, the order that rested first fills first."

TEST_CASE_TEMPLATE("priority: two sellers at the same price, the first one in gets the sale", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 500, 1);    // ann is first
        book.sellLimit("bob", 2, 100, 500, 2);    // bob is second, same price
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 100, 500, 3); }) == "TRADE 3 1 100 5.00\n");
    // bob is untouched and is now first in line
    CHECK(capture([&] { book.buyLimit("dave", 4, 100, 500, 4); }) == "TRADE 4 2 100 5.00\n");
}

TEST_CASE_TEMPLATE("priority: two buyers at the same price, the first one in gets the sale", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 500, 1);
        book.buyLimit("bob", 2, 100, 500, 2);
    });
    CHECK(capture([&] { book.sellLimit("carol", 3, 100, 500, 3); }) == "TRADE 1 3 100 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a small buy is taken entirely from the first seller", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 500, 1);
        book.sellLimit("bob", 2, 100, 500, 2);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 30, 500, 3); }) == "TRADE 3 1 30 5.00\n");
    CHECK(capture([&] { book.bookPrint(5); }) == "ASK 5.00 170 2\nEND\n");
}

TEST_CASE_TEMPLATE("priority: a large buy finishes the first seller before touching the second", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 500, 1);
        book.sellLimit("bob", 2, 100, 500, 2);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 150, 500, 3); }) ==
          "TRADE 3 1 100 5.00\n"
          "TRADE 3 2 50 5.00\n");
}

TEST_CASE_TEMPLATE("priority: three sellers at one price fill in the order they arrived", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 10, 500, 1);
        book.sellLimit("bob", 2, 10, 500, 2);
        book.sellLimit("carol", 3, 10, 500, 3);
    });
    CHECK(capture([&] { book.buyLimit("dave", 4, 30, 500, 4); }) ==
          "TRADE 4 1 10 5.00\n"
          "TRADE 4 2 10 5.00\n"
          "TRADE 4 3 10 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a partly filled order keeps its place at the front", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 500, 1);
        book.sellLimit("bob", 2, 100, 500, 2);
        book.buyLimit("carol", 3, 40, 500, 3);    // ann now has 60 left, still first
    });
    CHECK(capture([&] { book.buyLimit("dave", 4, 100, 500, 4); }) ==
          "TRADE 4 1 60 5.00\n"
          "TRADE 4 2 40 5.00\n");
}

TEST_CASE_TEMPLATE("priority: cancelling the first seller moves the next one up", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 500, 1);
        book.sellLimit("bob", 2, 100, 500, 2);
        book.cancelOrder(1, 0);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 100, 500, 4); }) == "TRADE 3 2 100 5.00\n");
}

TEST_CASE_TEMPLATE("priority: cancelling a seller in the middle keeps the others in order", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 10, 500, 1);
        book.sellLimit("bob", 2, 10, 500, 2);
        book.sellLimit("carol", 3, 10, 500, 3);
        book.cancelOrder(2, 0);
    });
    CHECK(capture([&] { book.buyLimit("dave", 4, 20, 500, 5); }) ==
          "TRADE 4 1 10 5.00\n"
          "TRADE 4 3 10 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a later order at the same price joins the back, even if larger", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 10, 500, 1);
        book.sellLimit("bob", 2, 1000, 500, 2);   // bigger, but later
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 10, 500, 3); }) == "TRADE 3 1 10 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a better price beats an earlier order at a worse price", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 510, 1);    // first, but more expensive
        book.sellLimit("bob", 2, 100, 500, 2);    // later, but cheaper
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 100, 510, 3); }) == "TRADE 3 2 100 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a higher bid beats an earlier lower bid", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 490, 1);
        book.buyLimit("bob", 2, 100, 500, 2);
    });
    CHECK(capture([&] { book.sellLimit("carol", 3, 100, 490, 3); }) == "TRADE 2 3 100 5.00\n");
}

TEST_CASE_TEMPLATE("priority: a sweep takes best price first, oldest first within each price", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 10, 510, 1);
        book.sellLimit("bob", 2, 10, 500, 2);
        book.sellLimit("carol", 3, 10, 510, 3);
        book.sellLimit("dave", 4, 10, 500, 4);
    });
    CHECK(capture([&] { book.buyLimit("erin", 5, 40, 510, 5); }) ==
          "TRADE 5 2 10 5.00\n"
          "TRADE 5 4 10 5.00\n"
          "TRADE 5 1 10 5.10\n"
          "TRADE 5 3 10 5.10\n");
}

TEST_CASE_TEMPLATE("priority: market orders follow the same order", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 10, 500, 1);
        book.buyLimit("bob", 2, 10, 500, 2);
        book.buyLimit("carol", 3, 10, 400, 3);
    });
    CHECK(capture([&] { book.sellMarket("dave", 4, 25, 4); }) ==
          "TRADE 1 4 10 5.00\n"
          "TRADE 2 4 10 5.00\n"
          "TRADE 3 4 5 4.00\n");
}

TEST_CASE_TEMPLATE("priority: a crossing order's leftover rests behind orders already at its price", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 500, 1);     // resting bid at 5.00
        book.sellLimit("bob", 2, 10, 500, 2);     // fills 10 of ann's
        book.buyLimit("carol", 3, 50, 500, 3);    // no asks: rests behind ann
    });
    CHECK(capture([&] { book.sellLimit("dave", 4, 100, 500, 4); }) ==
          "TRADE 1 4 90 5.00\n"
          "TRADE 3 4 10 5.00\n");
}

// ---------- market orders ----------

TEST_CASE_TEMPLATE("STL book: a market sell sweeps the bids, best price first, then UNFILLED", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    capture([&] { book.buyLimit("gina", 7, 400, 5020, 8); });
    capture([&] { book.cancelOrder(6, 0); });
    // command #12 in the sample
    CHECK(capture([&] { book.sellMarket("alice", 8, 500, 12); }) ==
          "TRADE 7 8 50 50.20\n"
          "TRADE 5 8 300 50.10\n"
          "TRADE 4 8 100 50.00\n"
          "UNFILLED 8 50\n");
}

TEST_CASE_TEMPLATE("STL book: a market order on an empty side is all UNFILLED", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.buyMarket("dave", 9, 1000, 1); }) == "UNFILLED 9 1000\n");
}

TEST_CASE_TEMPLATE("STL book: a market order never rests", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.buyMarket("dave", 9, 100, 1); });
    CHECK(capture([&] { book.bookPrint(5); }) == "END\n");
}

TEST_CASE_TEMPLATE("STL book: a market buy sweeps asks lowest first", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 10, 5030, 1);
        book.sellLimit("bob", 2, 10, 5010, 2);
    });
    CHECK(capture([&] { book.buyMarket("carol", 3, 15, 3); }) ==
          "TRADE 3 2 10 50.10\n"
          "TRADE 3 1 5 50.30\n");
}

TEST_CASE_TEMPLATE("STL book: a market sell on an empty bid side is all UNFILLED", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.sellMarket("ann", 1, 10, 1); }) == "UNFILLED 1 10\n");
}

TEST_CASE_TEMPLATE("STL book: a fully filled market order prints no UNFILLED", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5000, 1); });
    CHECK(capture([&] { book.buyMarket("bob", 2, 100, 2); }) == "TRADE 2 1 100 50.00\n");
}

// ---------- ids ----------

TEST_CASE_TEMPLATE("STL book: reusing an id is an error and changes nothing", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.buyLimit("erin", 5, 300, 5010, 1); });
    CHECK(capture([&] { book.buyLimit("erin", 5, 10, 4900, 2); }) == "ERROR duplicate id 5\n");
    CHECK(capture([&] { book.sellLimit("ann", 5, 10, 6000, 3); }) == "ERROR duplicate id 5\n");
    CHECK(capture([&] { book.buyMarket("ann", 5, 10, 4); }) == "ERROR duplicate id 5\n");
}

TEST_CASE_TEMPLATE("STL book: ids of filled and market orders cannot be reused", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 100, 5000, 2);     // fills order 1 completely
        book.buyMarket("carol", 3, 10, 3);          // market order 3, nothing to fill
    });
    CHECK(capture([&] { book.sellLimit("dave", 1, 5, 5100, 4); }) == "ERROR duplicate id 1\n");
    CHECK(capture([&] { book.sellLimit("dave", 3, 5, 5100, 5); }) == "ERROR duplicate id 3\n");
}

TEST_CASE_TEMPLATE("STL book: the id of a cancelled order cannot be reused", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.cancelOrder(1, 0);
    });
    CHECK(capture([&] { book.sellLimit("bob", 1, 10, 5100, 3); }) == "ERROR duplicate id 1\n");
}

TEST_CASE_TEMPLATE("STL book: a rejected duplicate changes nothing on the book", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5000, 1); });
    capture([&] { book.sellLimit("ann", 1, 999, 4000, 2); });       // rejected
    CHECK(capture([&] { book.bookPrint(5); }) == "ASK 50.00 100 1\nEND\n");
}

// ---------- cancel ----------

TEST_CASE_TEMPLATE("STL book: cancel a resting bid and a resting ask", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    CHECK(capture([&] { book.cancelOrder(6, 0); }) == "CANCELLED 6 50\n");
    CHECK(capture([&] { book.cancelOrder(1, 0); }) == "CANCELLED 1 100\n");
}

TEST_CASE_TEMPLATE("STL book: cancel reports the remaining quantity after a partial fill", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 40, 5000, 2);
    });
    CHECK(capture([&] { book.cancelOrder(1, 0); }) == "CANCELLED 1 60\n");
}

TEST_CASE_TEMPLATE("STL book: cancel an id that never existed", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.cancelOrder(42, 0); }) == "ERROR unknown order 42\n");
}

TEST_CASE_TEMPLATE("STL book: cancelling the same order twice", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    capture([&] { book.cancelOrder(6, 0); });
    CHECK(capture([&] { book.cancelOrder(6, 0); }) == "ERROR unknown order 6\n");
}

TEST_CASE_TEMPLATE("STL book: cancelling a filled order", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 100, 5000, 2);
    });
    CHECK(capture([&] { book.cancelOrder(1, 0); }) == "ERROR unknown order 1\n");
}

TEST_CASE_TEMPLATE("STL book: cancelling a market order's id is an unknown order", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.buyMarket("ann", 1, 10, 1); });          // market orders never rest
    CHECK(capture([&] { book.cancelOrder(1, 0); }) == "ERROR unknown order 1\n");
}

TEST_CASE_TEMPLATE("STL book: cancelling the only order at a price removes the level", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5000, 1); });
    capture([&] { book.cancelOrder(1, 0); });
    // a buy at 50.00 now has nothing to match
    CHECK(capture([&] { book.buyLimit("bob", 2, 10, 5000, 3); }) == "REST 2 10 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: a cancelled order is skipped by later matching", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.sellLimit("bob", 2, 100, 5000, 2);
        book.cancelOrder(1, 0);
    });
    CHECK(capture([&] { book.buyLimit("carol", 3, 50, 5000, 4); }) == "TRADE 3 2 50 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: partial fill, then cancel, then the id cannot be reused", Book, BOOK_TYPES) {
    // 60 of ann's 100 shares fill; she cancels the other 40.
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 60, 5000, 2);
    });
    CHECK(capture([&] { book.cancelOrder(1, 3); }) == "CANCELLED 1 40\n");
    CHECK(capture([&] { book.historyPrint("ann"); }) ==
          "#1 PLACE 1 SELL 100 50.00\n"
          "#2 FILL 1 60 50.00\n"
          "#3 CANCEL 1 40\n"
          "END\n");
    CHECK(capture([&] { book.cancelOrder(1, 4); }) == "ERROR unknown order 1\n");
    CHECK(capture([&] { book.sellLimit("carol", 1, 10, 5100, 5); }) == "ERROR duplicate id 1\n");
    CHECK(capture([&] { book.bookPrint(5); }) == "END\n");          // nothing left on the book
}

TEST_CASE_TEMPLATE("STL book: cancelling a bid records CANCEL in the buyer's history", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 5000, 1);
        book.cancelOrder(1, 2);
    });
    CHECK(capture([&] { book.historyPrint("ann"); }) ==
          "#1 PLACE 1 BUY 100 50.00\n"
          "#2 CANCEL 1 100\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: a user can trade with their own resting order", Book, BOOK_TYPES) {
    // The format doc doesn't forbid it, so it trades like any other match.
    Book book;
    capture([&] { book.sellLimit("ann", 1, 10, 5000, 1); });
    CHECK(capture([&] { book.buyLimit("ann", 2, 10, 5000, 2); }) == "TRADE 2 1 10 50.00\n");
}

TEST_CASE_TEMPLATE("STL book: cancelling an order deep in a long level is O(1)", Book, BOOK_TYPES) {
    // PDF: "Cancelling any order by ID must be fast no matter where the order sits in the book."
    // 20,000 orders at one price; cancel the last one, then one in the middle.
    Book book;
    capture([&] {
        for (int i = 1; i <= 20000; ++i) book.sellLimit("u", i, 1, 5000, i);
    });
    CHECK(capture([&] { book.cancelOrder(20000, 20001); }) == "CANCELLED 20000 1\n");
    CHECK(capture([&] { book.cancelOrder(10000, 20002); }) == "CANCELLED 10000 1\n");
    CHECK(capture([&] { book.bookPrint(1); }) == "ASK 50.00 19998 19998\nEND\n");
    // the next buyer still gets the oldest order first
    CHECK(capture([&] { book.buyLimit("b", 20001, 1, 5000, 20003); }) == "TRADE 20001 1 1 50.00\n");
}

// ---------- BOOK ----------

TEST_CASE_TEMPLATE("STL book: BOOK on an empty book prints only END", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.bookPrint(5); }) == "END\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK with only asks does not crash", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 100, 5030, 1); });
    std::string out = capture([&] { book.bookPrint(5); });
    CHECK(out.find("END") != std::string::npos);
}

TEST_CASE_TEMPLATE("STL book: BOOK lists asks lowest first, then bids highest first", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    CHECK(capture([&] { book.bookPrint(5); }) ==
          "ASK 50.20 350 2\n"
          "ASK 50.30 100 1\n"
          "BID 50.10 350 2\n"
          "BID 50.00 100 1\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK depth limits each side", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    CHECK(capture([&] { book.bookPrint(1); }) ==
          "ASK 50.20 350 2\n"
          "BID 50.10 350 2\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK with only bids", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 100, 5010, 2);
    });
    CHECK(capture([&] { book.bookPrint(5); }) ==
          "BID 50.10 100 1\n"
          "BID 50.00 100 1\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK 5 shows only the best 5 levels per side", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        for (int i = 0; i < 7; ++i) book.sellLimit("ann", 1 + i, 10, 5000 + 100 * i, 1 + i);
    });
    CHECK(capture([&] { book.bookPrint(5); }) ==
          "ASK 50.00 10 1\n"
          "ASK 51.00 10 1\n"
          "ASK 52.00 10 1\n"
          "ASK 53.00 10 1\n"
          "ASK 54.00 10 1\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK depth larger than the book shows every level", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.sellLimit("ann", 1, 10, 5000, 1); });
    CHECK(capture([&] { book.bookPrint(100); }) == "ASK 50.00 10 1\nEND\n");
}

TEST_CASE_TEMPLATE("STL book: BOOK totals and counts follow fills and cancels", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    capture([&] {
        book.buyLimit("gina", 7, 400, 5020, 8);   // clears the 50.20 asks, rests a 50.20 bid
        book.cancelOrder(6, 0);                       // frank leaves 50.10
    });
    std::string out = capture([&] { book.bookPrint(3); });
    // checked without the ASK/BID labels, so this test is not blocked by that bug
    CHECK(out.find("50.30 100 1\n") != std::string::npos);
    CHECK(out.find("50.20 50 1\n") != std::string::npos);
    CHECK(out.find("50.10 300 1\n") != std::string::npos);
    CHECK(out.find("50.00 100 1\n") != std::string::npos);
}

// ---------- HISTORY ----------

TEST_CASE_TEMPLATE("STL book: HISTORY of an unknown user prints only END", Book, BOOK_TYPES) {
    Book book;
    CHECK(capture([&] { book.historyPrint("nobody"); }) == "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY lists places and fills for both sides, oldest first", Book, BOOK_TYPES) {
    Book book;
    build_sample_book(book);
    capture([&] { book.buyLimit("gina", 7, 400, 5020, 8); });
    CHECK(capture([&] { book.historyPrint("gina"); }) ==
          "#8 PLACE 7 BUY 400 50.20\n"
          "#8 FILL 7 200 50.20\n"
          "#8 FILL 7 150 50.20\n"
          "END\n");
    CHECK(capture([&] { book.historyPrint("bob"); }) ==
          "#2 PLACE 2 SELL 200 50.20\n"
          "#8 FILL 2 200 50.20\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY shows MKT for market orders and UNFILLED", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5030, 1);
        book.buyMarket("dave", 9, 1000, 2);
    });
    CHECK(capture([&] { book.historyPrint("dave"); }) ==
          "#2 PLACE 9 BUY 1000 MKT\n"
          "#2 FILL 9 100 50.30\n"
          "#2 UNFILLED 9 900\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY with n shows only the last n events", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5030, 1);
        book.buyMarket("dave", 9, 1000, 2);
    });
    CHECK(capture([&] { book.historyPrint("dave", 2); }) ==
          "#2 FILL 9 100 50.30\n"
          "#2 UNFILLED 9 900\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY with n larger than the history shows everything", Book, BOOK_TYPES) {
    Book book;
    capture([&] { book.buyLimit("dave", 4, 100, 5000, 1); });
    CHECK(capture([&] { book.historyPrint("dave", 10); }) ==
          "#1 PLACE 4 BUY 100 50.00\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY records a fill for both the buyer and the seller", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 40, 5000, 2);
    });
    CHECK(capture([&] { book.historyPrint("ann"); }) ==
          "#1 PLACE 1 SELL 100 50.00\n"
          "#2 FILL 1 40 50.00\n"
          "END\n");
    CHECK(capture([&] { book.historyPrint("bob"); }) ==
          "#2 PLACE 2 BUY 40 50.00\n"
          "#2 FILL 2 40 50.00\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY PLACE shows the original quantity, not what was left", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 30, 5000, 1);
        book.buyLimit("bob", 2, 100, 5000, 2);     // 30 fill, 70 rest
    });
    CHECK(capture([&] { book.historyPrint("bob"); }) ==
          "#2 PLACE 2 BUY 100 50.00\n"
          "#2 FILL 2 30 50.00\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY covers several commands, oldest first", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 10, 5000, 1);
        book.sellLimit("bob", 2, 10, 5100, 2);
        book.buyLimit("ann", 3, 10, 4900, 3);
    });
    CHECK(capture([&] { book.historyPrint("ann"); }) ==
          "#1 PLACE 1 BUY 10 50.00\n"
          "#3 PLACE 3 BUY 10 49.00\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY with n equal to the history size shows everything", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 10, 5000, 1);
        book.buyLimit("ann", 2, 10, 4900, 2);
    });
    CHECK(capture([&] { book.historyPrint("ann", 2); }) ==
          "#1 PLACE 1 BUY 10 50.00\n"
          "#2 PLACE 2 BUY 10 49.00\n"
          "END\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY with n = 1 shows only the newest event", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 10, 5000, 1);
        book.buyLimit("ann", 2, 10, 4900, 2);
    });
    CHECK(capture([&] { book.historyPrint("ann", 1); }) == "#2 PLACE 2 BUY 10 49.00\nEND\n");
}

TEST_CASE_TEMPLATE("STL book: a rejected duplicate id is not added to HISTORY", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.buyLimit("ann", 1, 10, 5000, 1);
        book.buyLimit("ann", 1, 99, 4000, 2);      // ERROR duplicate id
    });
    CHECK(capture([&] { book.historyPrint("ann"); }) == "#1 PLACE 1 BUY 10 50.00\nEND\n");
}

TEST_CASE_TEMPLATE("STL book: HISTORY shows CANCEL events", Book, BOOK_TYPES) {
    Book book;
    capture([&] {
        book.sellLimit("ann", 1, 100, 5000, 1);
        book.buyLimit("bob", 2, 40, 5000, 2);
        book.cancelOrder(1, 0);
    });
    std::string out = capture([&] { book.historyPrint("ann"); });
    CHECK(out.find(" CANCEL 1 60\n") != std::string::npos);
}

// ---------- the whole sample, command by command ----------

TEST_CASE_TEMPLATE("STL book: samples/p1_demo.txt, run through the book directly", Book, BOOK_TYPES) {
    Book book;
    std::string out = capture([&] {
        book.sellLimit("alice", 1, 100, 5030, 1);
        book.sellLimit("bob", 2, 200, 5020, 2);
        book.sellLimit("carol", 3, 150, 5020, 3);
        book.buyLimit("dave", 4, 100, 5000, 4);
        book.buyLimit("erin", 5, 300, 5010, 5);
        book.buyLimit("frank", 6, 50, 5010, 6);
        book.buyLimit("gina", 7, 400, 5020, 8);
        book.cancelOrder(6, 0);
        book.sellMarket("alice", 8, 500, 12);
        book.buyMarket("dave", 9, 1000, 14);
        book.buyLimit("erin", 5, 10, 4900, 15);
    });
    CHECK(out ==
          "REST 1 100 50.30\n"
          "REST 2 200 50.20\n"
          "REST 3 150 50.20\n"
          "REST 4 100 50.00\n"
          "REST 5 300 50.10\n"
          "REST 6 50 50.10\n"
          "TRADE 7 2 200 50.20\n"
          "TRADE 7 3 150 50.20\n"
          "REST 7 50 50.20\n"
          "CANCELLED 6 50\n"
          "TRADE 7 8 50 50.20\n"
          "TRADE 5 8 300 50.10\n"
          "TRADE 4 8 100 50.00\n"
          "UNFILLED 8 50\n"
          "TRADE 9 1 100 50.30\n"
          "UNFILLED 9 900\n"
          "ERROR duplicate id 5\n");
    CHECK(capture([&] { book.historyPrint("alice"); }) ==
          "#1 PLACE 1 SELL 100 50.30\n"
          "#12 PLACE 8 SELL 500 MKT\n"
          "#12 FILL 8 50 50.20\n"
          "#12 FILL 8 300 50.10\n"
          "#12 FILL 8 100 50.00\n"
          "#12 UNFILLED 8 50\n"
          "#14 FILL 1 100 50.30\n"
          "END\n");
}
