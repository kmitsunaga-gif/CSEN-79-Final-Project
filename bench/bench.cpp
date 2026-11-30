// bench/bench.cpp
//   bench <time|m1|mem> <workload file> <W1|W2|W3> <main|bst|alt|hash> <out.csv>
//     time : median replay time and counters     (M2, M3, M4)
//     m1   : average and max counts per command  (M1)
//     mem  : live heap bytes per stored order    (M5)
//   Use a separate CSV file for m1, because its columns are different.
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef __APPLE__
#include <malloc/malloc.h>   // malloc_size
#else
#include <malloc.h>          // malloc_usable_size
#endif

#include "kit/bench.h"
#include "kit/counters.h"
#include "team/stock_book.h"

using namespace CSEN79_StockBook_team7;

// ---------- heap tracking, switched on only in mem mode ----------
namespace {
bool g_tracking = false;
long long g_liveBytes = 0;
long long g_liveBlocks = 0;

std::size_t blockSize(void* p) {
#ifdef __APPLE__
    return malloc_size(p);
#else
    return malloc_usable_size(p);
#endif
}
}  // namespace

void* operator new(std::size_t n) {
    void* p = std::malloc(n ? n : 1);
    if (!p) throw std::bad_alloc();
    if (g_tracking) {
        g_liveBytes += static_cast<long long>(blockSize(p));
        ++g_liveBlocks;
    }
    return p;
}
void operator delete(void* p) noexcept {
    if (p && g_tracking) {
        g_liveBytes -= static_cast<long long>(blockSize(p));
        --g_liveBlocks;
    }
    std::free(p);
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { ::operator delete(p); }
void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { ::operator delete(p); }

namespace {

// ---------- parsing, done once BEFORE any timing ----------
enum class Type { Buy, Sell, MarketBuy, MarketSell, Cancel, Book, History };

struct Command {
    Type type = Type::Book;
    std::string user;
    std::size_t id = 0;
    std::size_t qty = 0;
    long long price = 0;    // cents
    std::size_t n = 0;      // BOOK depth, or HISTORY count (0 = whole history)
    std::size_t num = 0;    // command number, used by HISTORY
};

bool toNumber(const std::string& s, std::size_t& out) {
    if (s.empty()) return false;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    try { out = std::stoull(s); }
    catch (const std::out_of_range&) { return false; }
    return out > 0;
}

bool toCents(const std::string& s, long long& out) {
    std::size_t dot = s.find('.');
    std::string whole = s.substr(0, dot);
    std::string frac = (dot == std::string::npos) ? "" : s.substr(dot + 1);
    if (whole.empty() || whole.size() > 15 || frac.size() > 2) return false;
    if (dot != std::string::npos && frac.empty()) return false;
    for (char c : whole + frac)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    frac.resize(2, '0');
    out = std::stoll(whole) * 100 + std::stoll(frac);
    return out > 0;
}

// Fills cmd from the words of one line. Returns false if the line is invalid.
bool parseCommand(const std::vector<std::string>& w, Command& cmd) {
    const std::size_t k = w.size();
    if ((w[0] == "BUY" || w[0] == "SELL") && k == 5) {
        cmd.type = (w[0] == "BUY") ? Type::Buy : Type::Sell;
        cmd.user = w[1];
        return toNumber(w[2], cmd.id) && toNumber(w[3], cmd.qty) && toCents(w[4], cmd.price);
    }
    if (w[0] == "MARKET" && k == 5 && (w[1] == "BUY" || w[1] == "SELL")) {
        cmd.type = (w[1] == "BUY") ? Type::MarketBuy : Type::MarketSell;
        cmd.user = w[2];
        return toNumber(w[3], cmd.id) && toNumber(w[4], cmd.qty);
    }
    if (w[0] == "CANCEL" && k == 2) {
        cmd.type = Type::Cancel;
        return toNumber(w[1], cmd.id);
    }
    if (w[0] == "BOOK" && k <= 2) {
        cmd.type = Type::Book;
        cmd.n = 5;
        return k == 1 || toNumber(w[1], cmd.n);
    }
    if (w[0] == "HISTORY" && (k == 2 || k == 3)) {
        cmd.type = Type::History;
        cmd.user = w[1];
        return k == 2 || toNumber(w[2], cmd.n);
    }
    return false;
}

std::vector<Command> parseWorkload(const std::vector<std::string>& lines) {
    std::vector<Command> cmds;
    cmds.reserve(lines.size());
    std::size_t num = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::istringstream iss(lines[i]);
        std::vector<std::string> words;
        for (std::string word; iss >> word;) words.push_back(word);
        if (words.empty() || words[0][0] == '#') continue;   // not numbered
        ++num;
        if (words.size() == 1 && words[0] == "STATS") continue;   // not benchmarked
        Command cmd;
        cmd.num = num;
        if (!parseCommand(words, cmd))
            throw std::runtime_error("bad command on line " + std::to_string(i + 1) + ": " + lines[i]);
        cmds.push_back(cmd);
    }
    if (cmds.empty()) throw std::runtime_error("workload has no commands");
    return cmds;
}

const char* typeName(Type t) {
    switch (t) {
        case Type::Buy:        return "BUY";
        case Type::Sell:       return "SELL";
        case Type::MarketBuy:  return "MARKET_BUY";
        case Type::MarketSell: return "MARKET_SELL";
        case Type::Cancel:     return "CANCEL";
        case Type::Book:       return "BOOK";
        case Type::History:    return "HISTORY";
    }
    return "UNKNOWN";
}

template <class Traits>
void execute(stock_book<Traits>& book, const Command& c) {
    switch (c.type) {
        case Type::Buy:        book.buyLimit(c.user, c.id, c.qty, c.price, c.num);  break;
        case Type::Sell:       book.sellLimit(c.user, c.id, c.qty, c.price, c.num); break;
        case Type::MarketBuy:  book.buyMarket(c.user, c.id, c.qty, c.num);          break;
        case Type::MarketSell: book.sellMarket(c.user, c.id, c.qty, c.num);         break;
        case Type::Cancel:     book.cancelOrder(c.id, c.num);                       break;
        case Type::Book:       book.bookPrint(c.n);                                 break;
        case Type::History:
            if (c.n == 0) book.historyPrint(c.user);
            else          book.historyPrint(c.user, c.n);
            break;
    }
}

// ---------- M2/M3/M4: timing ----------
template <class Traits>
void benchTime(const std::vector<Command>& cmds, const std::string& workload,
               const std::string& impl, const std::string& csvPath) {
    const int runs = 5;
    std::unique_ptr<stock_book<Traits>> book;
    kit::Counters total;

    double ns = kit::median_ns(runs,
        [&] {   // untimed: destroy the old book, build a fresh one, zero the counters
            book.reset();
            book.reset(new stock_book<Traits>(true));
            book->resetStats();   // after the old book is destroyed
        },
        [&] { for (const Command& c : cmds) execute(*book, c); },   // timed
        [&] { total += book->totalStats(); });                      // untimed

    kit::Counters perRun;   // BenchRow wants ONE run's counters
    perRun.comparisons = total.comparisons / runs;
    perRun.visits      = total.visits / runs;
    perRun.allocations = total.allocations / runs;
    perRun.moves       = total.moves / runs;
    for (const auto& [name, value] : total.extra) perRun.extra[name] = value / runs;

    kit::CsvWriter csv(csvPath);
    csv.row({"team7", "orderbook", workload, impl, static_cast<std::uint64_t>(cmds.size()),
             "replay", runs, ns, perRun});
}

// ---------- M1: counters per command type ----------
struct Bucket { std::uint64_t n = 0, sumC = 0, maxC = 0, sumV = 0, maxV = 0; };

template <class Traits>
void benchM1(const std::vector<Command>& cmds, const std::string& workload,
             const std::string& impl, const std::string& csvPath) {
    stock_book<Traits> book(true);
    std::map<std::string, Bucket> buckets;

    for (const Command& cmd : cmds) {
        book.resetStats();   // count this command only
        execute(book, cmd);
        const kit::Counters c = book.totalStats();

        Bucket& b = buckets[typeName(cmd.type)];
        ++b.n;
        b.sumC += c.comparisons;
        b.sumV += c.visits;
        b.maxC = std::max<std::uint64_t>(b.maxC, c.comparisons);
        b.maxV = std::max<std::uint64_t>(b.maxV, c.visits);
    }

    bool fresh = true;
    {
        std::ifstream probe(csvPath);
        fresh = !probe || probe.peek() == std::ifstream::traits_type::eof();
    }
    std::ofstream out(csvPath, std::ios::app);
    if (!out) throw std::runtime_error("cannot write " + csvPath);
    if (fresh)
        out << "workload,impl,n,command,count,avg_comparisons,max_comparisons,avg_visits,max_visits\n";
    for (const auto& [type, b] : buckets) {
        const double count = static_cast<double>(b.n);
        out << workload << ',' << impl << ',' << cmds.size() << ',' << type << ',' << b.n << ','
            << static_cast<double>(b.sumC) / count << ',' << b.maxC << ','
            << static_cast<double>(b.sumV) / count << ',' << b.maxV << '\n';
    }
}

// ---------- M5: memory ----------
template <class Traits>
void benchMem(const std::vector<Command>& cmds, const std::string& workload,
              const std::string& impl, const std::string& csvPath) {
    g_liveBytes = 0;
    g_liveBlocks = 0;
    g_tracking = true;   // on before the book exists, so every block it owns is counted

    std::unique_ptr<stock_book<Traits>> book(new stock_book<Traits>(true));
    for (const Command& c : cmds) execute(*book, c);

    const long long bytes = g_liveBytes;
    const long long blocks = g_liveBlocks;
    const std::uint64_t orders = book->idOrderMap.size();   // every accepted order stays indexed
    book.reset();
    g_tracking = false;

    kit::Counters c;
    c.extra["live_bytes"] = static_cast<std::uint64_t>(bytes);
    c.extra["live_blocks"] = static_cast<std::uint64_t>(blocks);
    c.extra["orders"] = orders;
    c.extra["bytes_per_order"] = orders ? static_cast<std::uint64_t>(bytes) / orders : 0;

    kit::CsvWriter csv(csvPath);
    csv.row({"team7", "orderbook", workload, impl, static_cast<std::uint64_t>(cmds.size()),
             "memory", 1, 0.0, c});
}

template <class Traits>
void dispatch(const std::string& mode, const std::vector<Command>& cmds,
              const std::string& workload, const std::string& impl, const std::string& csv) {
    // Drop the book's printing so the terminal is never measured.
    std::streambuf* screen = std::cout.rdbuf(nullptr);
    if (mode == "time")    benchTime<Traits>(cmds, workload, impl, csv);
    else if (mode == "m1") benchM1<Traits>(cmds, workload, impl, csv);
    else                   benchMem<Traits>(cmds, workload, impl, csv);
    std::cout.rdbuf(screen);
}

}  // namespace

int main(int argc, char** argv) {
    const char* usage =
        "usage: bench <time|m1|mem> <workload file> <W1|W2|W3> <main|bst|alt|hash> <out.csv>\n";
    if (argc != 6) {
        std::cerr << usage;
        return 1;
    }
    const std::string mode = argv[1], file = argv[2], workload = argv[3], impl = argv[4], csv = argv[5];
    if (mode != "time" && mode != "m1" && mode != "mem") {
        std::cerr << usage;
        return 1;
    }
    try {
        const std::vector<Command> cmds = parseWorkload(kit::read_lines(file));
        if      (impl == "main") dispatch<HandBuiltTraits>(mode, cmds, workload, impl, csv);
        else if (impl == "bst")  dispatch<BstTraits>(mode, cmds, workload, impl, csv);
        else if (impl == "alt")  dispatch<StdTraits>(mode, cmds, workload, impl, csv);
        else if (impl == "hash") dispatch<HashIdTraits>(mode, cmds, workload, impl, csv);
        else {
            std::cerr << usage;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "bench error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
