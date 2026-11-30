#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "kit/bench.h"     // Benchmark helpers (median_ns, CsvWriter, BenchRow)
#include "kit/counters.h"  // Performance counter struct used by BenchRow
#include "vector.h"

namespace {

struct ResetStlVector {
    std::vector<int>& vec;
    void operator()() const {
        // Start fresh with an empty vector before each timed run (not timed).
        vec = std::vector<int>{};
    }
};

struct PushBackStlVector {
    std::vector<int>& vec;
    std::uint64_t count;
    void operator()() const {
        // Timed part: add `count` numbers one by one at the end.
        for (std::uint64_t i = 0; i < count; ++i) {
            vec.push_back(static_cast<int>(i));
        }
    }
};

struct ResetCustomVector {
    CSEN79_StockBook_team7::vector<int>& vec;
    void operator()() const {
        // Start fresh with an empty custom vector before each timed run (not timed).
        vec = CSEN79_StockBook_team7::vector<int>{};
    }
};

struct PushBackCustomVector {
    CSEN79_StockBook_team7::vector<int>& vec;
    std::uint64_t count;
    void operator()() const {
        // Timed part: add `count` numbers one by one using our custom push_back.
        for (std::uint64_t i = 0; i < count; ++i) {
            vec.push_back(static_cast<int>(i));
        }
    }
};

}  // namespace

int main() {
    // Path where the benchmark results will be saved; CsvWriter adds headers if new.
    const std::string csv_path = "results/vector_bench.csv";
    kit::CsvWriter writer(csv_path);

    // How many timed runs to do per size (median_ns also does 1 untimed warm-up run first).
    const int runs = 5;

    // Test with 100, 1,000, 10,000, 100,000, and 1,000,000 items.
    for (std::uint64_t n : {100ULL, 1000ULL, 10000ULL, 100000ULL, 1000000ULL}) {

    
        
// --------- 1. Test standard std::vector<int> --------- //
        
        std::vector<int> stl_vec;
        ResetStlVector reset_stl{stl_vec};
        PushBackStlVector push_stl{stl_vec, n};

        double stl_median_ns = kit::median_ns(runs, reset_stl, push_stl);

        writer.row(kit::BenchRow{
            "team7",
            "vector_cmp",
            "push_back_seq",
            "std_vector",
            n,
            "push_back",
            runs,
            stl_median_ns,
            kit::Counters{}
        });

// --------- 1. Test handmade vector --------- //
        
        CSEN79_StockBook_team7::vector<int> custom_vec;
        ResetCustomVector reset_custom{custom_vec};
        PushBackCustomVector push_custom{custom_vec, n};

        double custom_median_ns = kit::median_ns(runs, reset_custom, push_custom);

        writer.row(kit::BenchRow{
            "team7",
            "vector_cmp",
            "push_back_seq",
            "custom_vector",
            n,
            "push_back",
            runs,
            custom_median_ns,
            kit::Counters{}
        });
    }

    std::cout << "Wrote benchmark results to " << csv_path << "\n";
    return 0;
}
