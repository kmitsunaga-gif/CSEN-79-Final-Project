#include <cstdint>   
#include <iostream>  
#include <vector>   

#include "kit/bench.h"     // Benchmark helpers (median_ns, CsvWriter, BenchRow)
#include "kit/counters.h"  // Performance counter struct used by BenchRow
#include "vector.h"       


/* NOTES

+ #include "kit/counters.h"
  // private member:
+ kit::Counters stats_;
  // public:
+ const kit::Counters& stats() const { return stats_; }
+ void reset_stats() { stats_.reset(); }
  // in reserve(), right after allocating `bigger`:
+ KIT_COUNT(stats_, allocations);
+ KIT_COUNT_EXTRA(stats_, "resizes");
+ KIT_COUNT_N(stats_, moves, used_slots);
  // in the constructor and copy constructor, after `new value_type[...]`:
+ KIT_COUNT(stats_, allocations);

    */


int main() {

    // Path where the benchmark results will be saved; CsvWriter adds headers if new
    const std::string csv_path = "results/vector_bench.csv";
    kit::CsvWriter writer(csv_path);

    // How many timed runs to do per size (median_ns also does 1 untimed warm-up run first)
    const int runs = 5;

    // Test with 100, 1,000, and 10,000 items
    for (std::uint64_t n : {100ULL, 1000ULL, 10000ULL}) {

        // --- 1. Test standard std::vector<int> ---

        std::vector<int> stl_vec;

        double stl_median_ns = kit::median_ns(
            runs,
            [&] { // KIMI NOTE: Leave comment talking about [&], or rewrite if time
                // Start fresh with an empty vector before each timed run (not timed)
                stl_vec = std::vector<int>{};
            },
            [&] {
                // Timed part: add n numbers one by one at the end
                for (std::uint64_t i = 0; i < n; ++i) {
                    stl_vec.push_back(static_cast<int>(i));
                }
            });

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

 // --- 2. Test handmade vector ---

        CSEN79_StockBook_team7::vector<int> custom_vec;

        double custom_median_ns = kit::median_ns(
            runs,
            [&] {
                // Start fresh with an empty custom vector before each timed run (not timed)
                custom_vec = CSEN79_StockBook_team7::vector<int>{};
            },
            [&] {
                // Timed part: add n numbers one by one using our custom push_back
                for (std::uint64_t i = 0; i < n; ++i) {
                    custom_vec.push_back(static_cast<int>(i));
                }
            });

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

    // Print a done message to std::cerr so it doesn't mess up the CSV file
    std::cerr << "Wrote benchmark results to " << csv_path << "\n";
    return 0;
}
