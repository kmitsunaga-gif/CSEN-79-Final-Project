// bench/bench.cpp
//   bench time <workload file> <W1|W2|W3> <main|bst|alt> <out.csv>
//   bench m1   <workload file> <W1|W2|W3> <main|bst|alt> <out.csv>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "kit/bench.h"
#include "kit/counters.h"
#include "team/commands.h"
#include "team/stock_book.h"

using namespace CSEN79_StockBook_team7;

// ---------- M2/M3/M4: timing ----------
template <class Traits>
void benchTime(const std::vector<std::string>& lines, const std::string& workload,
               const std::string& impl, const std::string& csvPath) {
    const int runs = 5;
    std::unique_ptr<stock_book<Traits>> book;
    std::size_t cmdNum = 0;
    kit::Counters total;

    double ns = kit::median_ns(runs,
        [&] { book.reset(new stock_book<Traits>(true)); books->resetStats(); cmdNum = 0; },        // untimed: fresh book
        [&] { for (const auto& l : lines) executeLine(*book, l, cmdNum, std::cout, true); },  // timed
        [&] { total += book->totalStats(); });                                // untimed

    kit::Counters perRun;                      // BenchRow wants ONE run's counters
    perRun.comparisons = total.comparisons / runs;
    perRun.visits      = total.visits / runs;
    perRun.allocations = total.allocations / runs;
    perRun.moves       = total.moves / runs;
    for (const auto& [k, v] : total.extra) perRun.extra[k] = v / runs;

    kit::CsvWriter csv(csvPath);
    csv.row({"team7", "orderbook", workload, impl, static_cast<std::uint64_t>(lines.size()),
             "replay", runs, ns, perRun});
}

// ---------- M1: counters per command type ----------
struct Bucket { std::uint64_t n = 0, sumC = 0, maxC = 0, sumV = 0, maxV = 0; };

template <class Traits>
void benchM1(const std::vector<std::string>& lines, const std::string& workload,
             const std::string& impl, const std::string& csvPath) {
    stock_book<Traits> book(true);
    std::size_t cmdNum = 0;
    std::map<std::string, Bucket> buckets;

    for (const auto& line : lines) {
        std::istringstream iss(line);
        std::string type;
        if (!(iss >> type) || type[0] == '#') continue;      // same rule as executeLine

        book.resetStats();                                     // counters for this command only
        executeLine(book, line, cmdNum, std::cout, true);
        kit::Counters c = book.totalStats();

        Bucket& b = buckets[type];
        ++b.n;
        b.sumC += c.comparisons;  b.maxC = std::max<std::uint64_t>(b.maxC, c.comparisons);
        b.sumV += c.visits;       b.maxV = std::max<std::uint64_t>(b.maxV, c.visits);
    }

    bool fresh = !std::ifstream(csvPath).good();
    std::ofstream out(csvPath, std::ios::app);
    if (fresh) out << "workload,impl,n,command,count,avg_comparisons,max_comparisons,avg_visits,max_visits\n";
    for (const auto& [type, b] : buckets)
        out << workload << ',' << impl << ',' << lines.size() << ',' << type << ',' << b.n << ','
            << static_cast<double>(b.sumC) / b.n << ',' << b.maxC << ','
            << static_cast<double>(b.sumV) / b.n << ',' << b.maxV << '\n';
}

//KIMI ADDED: ---------- M5: memory footprint, bytes per stored element ----------

template <class Traits>
void benchMem(const std::vector<std::string>& lines, const std::string& workload, const std::string& impl, const std::string& csvPath) {
  
    stock_book<Traits> book(true);
    std::size_t cmdNum = 0; 
    std::uint64_t stored = 0;

    for (const auto& line : lines) { 
      
        std::istringstream iss(line); 
        std::string type; 
        if (!(iss >> type) || type[0] == '#') continue; 
        if (type == "BUY" || type == "SELL" || type == "MARKET") ++stored; 
        executeLine(book, line, cmdNum, std::cout, true); 
    } 

    kit::Counters c = book.totalStats(); 
    std::uint64_t bytes = stored * sizeof(Order) + c.allocations * 32; 
    c.extra["bytes_per_elem"] = stored ? bytes / stored : 0;

    kit::CsvWriter csv(csvPath); 
    csv.row({"team7", "orderbook", workload, impl, static_cast<std::uint64_t>(lines.size()),
             "memory", 1, 0.0, c}); 
} //ADDED_END

template <class Traits>
void dispatch(const std::string& mode, const std::vector<std::string>& lines,
              const std::string& workload, const std::string& impl, const std::string& csv) {
    if (mode == "time") benchTime<Traits>(lines, workload, impl, csv);
    else                benchM1<Traits>(lines, workload, impl, csv);
}

int main(int argc, char** argv) {
    if (argc != 6) {
        std::cerr << "usage: bench <time|m1> <workload file> <W1|W2|W3> <main|bst|alt> <out.csv>\n";
        return 1;
    }
    std::string mode = argv[1], file = argv[2], workload = argv[3], impl = argv[4], csv = argv[5];
    if (mode != "time" && mode != "m1") { std::cerr << "mode must be time or m1\n"; return 1; }
    try {
        std::vector<std::string> lines = kit::read_lines(file);   // before any timing
        if      (impl == "main") dispatch<HandBuiltTraits>(mode, lines, workload, impl, csv);
        else if (impl == "bst")  dispatch<BstTraits>(mode, lines, workload, impl, csv);
        else if (impl == "alt")  dispatch<StdTraits>(mode, lines, workload, impl, csv);
        else { std::cerr << "impl must be main, bst, or alt\n"; return 1; }
    } catch (const std::exception& e) {
        std::cerr << "bench error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
