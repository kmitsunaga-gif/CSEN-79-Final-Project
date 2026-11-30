#include <cstdint>
#include <iostream>
#include <iterator>
#include <list>
#include <string>

#include "doubly_linked_list.h"
#include "kit/bench.h"     // Benchmark helpers (median_ns, CsvWriter, BenchRow)
#include "kit/counters.h"  // Performance counter struct used by BenchRow

namespace {

using CustomList = CSEN79_StockBook_team7::doubly_linked_list<int>;

// Helper to populate a list with `count` elements outside the timed window.
template <typename ListT>
void fill_list(ListT& lst, std::uint64_t count) {
    lst.clear();
    for (std::uint64_t i = 0; i < count; ++i) {
        lst.push_back(static_cast<int>(i));
    }
}

// ---------- 1. push_back ----------

struct ResetPushStl {
    std::list<int>& lst;
    void operator()() const { lst.clear(); }
};

struct RunPushStl {
    std::list<int>& lst;
    std::uint64_t count;
    void operator()() const {
        for (std::uint64_t i = 0; i < count; ++i) {
            lst.push_back(static_cast<int>(i));
        }
    }
};

struct ResetPushCustom {
    CustomList& lst;
    void operator()() const {
        lst.clear();
        CustomList::reset_stats();
    }
};

struct RunPushCustom {
    CustomList& lst;
    std::uint64_t count;
    void operator()() const {
        for (std::uint64_t i = 0; i < count; ++i) {
            lst.push_back(static_cast<int>(i));
        }
    }
};

// ---------- 2. pop_front ----------

struct ResetPopFrontStl {
    std::list<int>& lst;
    std::uint64_t count;
    void operator()() const { fill_list(lst, count); }
};

struct RunPopFrontStl {
    std::list<int>& lst;
    void operator()() const {
        while (!lst.empty()) {
            lst.pop_front();
        }
    }
};

struct ResetPopFrontCustom {
    CustomList& lst;
    std::uint64_t count;
    void operator()() const {
        fill_list(lst, count);
        CustomList::reset_stats();
    }
};

struct RunPopFrontCustom {
    CustomList& lst;
    void operator()() const {
        while (!lst.empty()) {
            lst.pop_front();
        }
    }
};

// ---------- 3. erase(iterator) ----------
// Advances an iterator from begin() to end() and erases every element in place.
// Note: doubly_linked_list::erase() returns an iterator to the successor node.

struct ResetEraseStl {
    std::list<int>& lst;
    std::uint64_t count;
    void operator()() const { fill_list(lst, count); }
};

struct RunEraseStl {
    std::list<int>& lst;
    void operator()() const {
        auto it = lst.begin();
        while (it != lst.end()) {
            it = lst.erase(it);
        }
    }
};

struct ResetEraseCustom {
    CustomList& lst;
    std::uint64_t count;
    void operator()() const {
        fill_list(lst, count);
        CustomList::reset_stats();
    }
};

struct RunEraseCustom {
    CustomList& lst;
    void operator()() const {
        auto it = lst.begin();
        while (it != lst.end()) {
            it = lst.erase(it);
        }
    }
};

// ---------- 4. Iterator traversal (forward ++ and backward -- from end()) ----------

struct ResetTraverseStl {
    std::list<int>& lst;
    std::uint64_t count;
    void operator()() const {
        if (lst.size() != count) {
            fill_list(lst, count);
        }
    }
};

struct RunTraverseStl {
    const std::list<int>& lst;
    volatile std::uint64_t& sink;
    void operator()() const {
        std::uint64_t acc = 0;
        for (auto it = lst.begin(); it != lst.end(); ++it) {
            acc += static_cast<std::uint64_t>(*it);
        }
        if (!lst.empty()) {
            auto it = lst.end();
            do {
                --it;
                acc += static_cast<std::uint64_t>(*it);
            } while (it != lst.begin());
        }
        sink = acc;
    }
};

struct ResetTraverseCustom {
    CustomList& lst;
    std::uint64_t count;
    void operator()() const {
        if (lst.size() != count) {
            fill_list(lst, count);
        }
        CustomList::reset_stats();
    }
};

struct RunTraverseCustom {
    const CustomList& lst;
    volatile std::uint64_t& sink;
    void operator()() const {
        std::uint64_t acc = 0;
        for (auto it = lst.begin(); it != lst.end(); ++it) {
            acc += static_cast<std::uint64_t>(*it);
        }
        if (!lst.empty()) {
            auto it = lst.end();
            do {
                --it;
                acc += static_cast<std::uint64_t>(*it);
            } while (it != lst.begin());
        }
        sink = acc;
    }
};

}  // namespace

int main() {
    const std::string csv_path = "results/doubly_linked_list_bench.csv";
    kit::CsvWriter writer(csv_path);

    const int runs = 5;
    volatile std::uint64_t sink = 0;

    for (std::uint64_t n : {100ULL, 1000ULL, 10000ULL, 100000ULL, 1000000ULL}) {
        // ---- push_back ----
        {
            std::list<int> stl_list;
            double stl_ns = kit::median_ns(
                runs, ResetPushStl{stl_list}, RunPushStl{stl_list, n});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "push_back_seq", "std_list",
                n, "push_back", runs, stl_ns, kit::Counters{}});

            CustomList custom_list;
            double custom_ns = kit::median_ns(
                runs, ResetPushCustom{custom_list}, RunPushCustom{custom_list, n});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "push_back_seq", "custom_doubly_linked_list",
                n, "push_back", runs, custom_ns, CustomList::stats()});
        }

        // ---- pop_front ----
        {
            std::list<int> stl_list;
            double stl_ns = kit::median_ns(
                runs, ResetPopFrontStl{stl_list, n}, RunPopFrontStl{stl_list});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "pop_front_drain", "std_list",
                n, "pop_front", runs, stl_ns, kit::Counters{}});

            CustomList custom_list;
            double custom_ns = kit::median_ns(
                runs, ResetPopFrontCustom{custom_list, n}, RunPopFrontCustom{custom_list});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "pop_front_drain", "custom_doubly_linked_list",
                n, "pop_front", runs, custom_ns, CustomList::stats()});
        }

        // ---- erase(iterator) ----
        {
            std::list<int> stl_list;
            double stl_ns = kit::median_ns(
                runs, ResetEraseStl{stl_list, n}, RunEraseStl{stl_list});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "erase_iter_seq", "std_list",
                n, "erase", runs, stl_ns, kit::Counters{}});

            CustomList custom_list;
            double custom_ns = kit::median_ns(
                runs, ResetEraseCustom{custom_list, n}, RunEraseCustom{custom_list});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "erase_iter_seq", "custom_doubly_linked_list",
                n, "erase", runs, custom_ns, CustomList::stats()});
        }

        // ---- iterator traversal (forward ++ and reverse --) ----
        {
            std::list<int> stl_list;
            double stl_ns = kit::median_ns(
                runs, ResetTraverseStl{stl_list, n}, RunTraverseStl{stl_list, sink});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "iter_bidi_traverse", "std_list",
                n, "iterator_traversal", runs, stl_ns, kit::Counters{}});

            CustomList custom_list;
            double custom_ns = kit::median_ns(
                runs, ResetTraverseCustom{custom_list, n}, RunTraverseCustom{custom_list, sink});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "iter_bidi_traverse", "custom_doubly_linked_list",
                n, "iterator_traversal", runs, custom_ns, CustomList::stats()});
        }
    }

    std::cout << "Wrote benchmark results to " << csv_path << "\n";
    return 0;
}
