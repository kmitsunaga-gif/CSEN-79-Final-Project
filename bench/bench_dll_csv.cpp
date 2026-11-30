#include <cstdint>
#include <iostream>
#include <iterator>
#include <list>
#include <string>
#include <forward_list>
#include <vector>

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

// Helper to populate std::vector outside timed window
void fill_vec(std::vector<int>& v, std::uint64_t count) {
    v.clear();
    v.reserve(count);
    for (std::uint64_t i = 0; i < count; ++i) {
        v.push_back(static_cast<int>(i));
    }
}

// Helper to populate std::forward_list in order (0 .. count-1) outside timed window
void fill_fwd(std::forward_list<int>& fl, std::uint64_t count) {
    fl.clear();
    auto before = fl.before_begin();
    for (std::uint64_t i = 0; i < count; ++i) {
        before = fl.insert_after(before, static_cast<int>(i));
    }
}

// ---------- std::vector functors ----------

struct ResetPushVec {
    std::vector<int>& v;
    void operator()() const {
        v.clear();
        v.shrink_to_fit(); // Forces reallocation growth (amortized O(1)) each run
    }
};

struct RunPushVec {
    std::vector<int>& v;
    std::uint64_t count;
    void operator()() const {
        for (std::uint64_t i = 0; i < count; ++i) {
            v.push_back(static_cast<int>(i));
        }
    }
};

struct ResetPopFrontVec {
    std::vector<int>& v;
    std::uint64_t count;
    void operator()() const { fill_vec(v, count); }
};

struct RunPopFrontVec {
    std::vector<int>& v;
    void operator()() const {
        while (!v.empty()) {
            v.erase(v.begin()); // O(K) shift per removal
        }
    }
};

struct ResetEraseVec {
    std::vector<int>& v;
    std::uint64_t count;
    void operator()() const { fill_vec(v, count); }
};

struct RunEraseVec {
    std::vector<int>& v;
    void operator()() const {
        auto it = v.begin();
        while (it != v.end()) {
            it = v.erase(it); // O(K) shift + returns valid next iterator
        }
    }
};

struct ResetTraverseVec {
    std::vector<int>& v;
    std::uint64_t count;
    void operator()() const {
        if (v.size() != count) fill_vec(v, count);
    }
};

struct RunTraverseVec {
    const std::vector<int>& v;
    volatile std::uint64_t& sink;
    void operator()() const {
        std::uint64_t acc = 0;
        for (auto it = v.begin(); it != v.end(); ++it) {
            acc += static_cast<std::uint64_t>(*it);
        }
        if (!v.empty()) {
            auto it = v.end();
            do {
                --it;
                acc += static_cast<std::uint64_t>(*it);
            } while (it != v.begin());
        }
        sink = acc;
    }
};

// ---------- std::forward_list functors ----------

struct ResetPushFwd {
    std::forward_list<int>& fl;
    void operator()() const { fl.clear(); }
};

// Uses insert_after(tail) to mirror TailForwardList::push_back in O(1)
struct RunPushFwd {
    std::forward_list<int>& fl;
    std::uint64_t count;
    void operator()() const {
        auto tail = fl.before_begin();
        for (std::uint64_t i = 0; i < count; ++i) {
            tail = fl.insert_after(tail, static_cast<int>(i));
        }
    }
};

struct ResetPopFrontFwd {
    std::forward_list<int>& fl;
    std::uint64_t count;
    void operator()() const { fill_fwd(fl, count); }
};

struct RunPopFrontFwd {
    std::forward_list<int>& fl;
    void operator()() const {
        while (!fl.empty()) {
            fl.pop_front(); // O(1)
        }
    }
};

// Mirrors singly_linked_list erase(it): must find predecessor from before_begin() -> O(K)
struct ResetEraseFwd {
    std::forward_list<int>& fl;
    std::uint64_t count;
    void operator()() const { fill_fwd(fl, count); }
};

struct RunEraseFwd {
    std::forward_list<int>& fl;
    std::uint64_t count = 0;
    void operator()() const {
        for (std::uint64_t rem = count; rem > 0; --rem) {
            // Pick a target iterator (e.g., midpoint) knowing ONLY `target`, not `prev`
            auto target = fl.begin();
            std::advance(target, rem / 2);

            // Walk from before_begin() to find the node immediately preceding `target`
            auto prev = fl.before_begin();
            while (std::next(prev) != target) {
                ++prev;
            }
            fl.erase_after(prev);
        }
    }
};

struct ResetTraverseFwd {
    std::forward_list<int>& fl;
    std::uint64_t count;
    void operator()() const {
        if (fl.empty()) fill_fwd(fl, count);
    }
};

// Forward-only scan (forward_list has no -- operator; runs 2 forward passes to match 2*N visits)
struct RunTraverseFwd {
    const std::forward_list<int>& fl;
    volatile std::uint64_t& sink;
    void operator()() const {
        std::uint64_t acc = 0;
        for (int pass = 0; pass < 2; ++pass) {
            for (auto it = fl.begin(); it != fl.end(); ++it) {
                acc += static_cast<std::uint64_t>(*it);
            }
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

            
            std::vector<int> vec;
            double vec_ns = kit::median_ns(
                runs, ResetPushVec{vec}, RunPushVec{vec, n});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "push_back_seq", "std_vector",
                n, "push_back", runs, vec_ns, kit::Counters{}});

            std::forward_list<int> fwd;
            double fwd_ns = kit::median_ns(
                runs, ResetPushFwd{fwd}, RunPushFwd{fwd, n});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "push_back_seq", "std_forward_list",
                n, "push_back", runs, fwd_ns, kit::Counters{}});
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


            if (n <= 10000ULL) { // Guard against O(N^2) shift runtime at N >= 100,000
                std::vector<int> vec;
                double vec_ns = kit::median_ns(
                    runs, ResetPopFrontVec{vec, n}, RunPopFrontVec{vec});
                writer.row(kit::BenchRow{
                    "team7", "dll_cmp", "pop_front_drain", "std_vector",
                    n, "pop_front", runs, vec_ns, kit::Counters{}});
            }

            std::forward_list<int> fwd;
            double fwd_ns = kit::median_ns(
                runs, ResetPopFrontFwd{fwd, n}, RunPopFrontFwd{fwd});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "pop_front_drain", "std_forward_list",
                n, "pop_front", runs, fwd_ns, kit::Counters{}});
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

            if (n <= 10000ULL) { // Guard against O(N^2) shift runtime at N >= 100,000
                std::vector<int> vec;
                double vec_ns = kit::median_ns(
                    runs, ResetEraseVec{vec, n}, RunEraseVec{vec});
                writer.row(kit::BenchRow{
                    "team7", "dll_cmp", "erase_iter_seq", "std_vector",
                    n, "erase", runs, vec_ns, kit::Counters{}});
            }

            if (n <= 10000ULL) { // Guard against O(K) predecessor-scan runtime at N >= 100,000, or else it takes too long
                std::forward_list<int> fwd;
                double fwd_ns = kit::median_ns(
                    runs, ResetEraseFwd{fwd, n}, RunEraseFwd{fwd, n});
                writer.row(kit::BenchRow{
                    "team7", "dll_cmp", "erase_iter_seq", "std_forward_list",
                    n, "erase", runs, fwd_ns, kit::Counters{}});
            }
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

            std::vector<int> vec;
            double vec_ns = kit::median_ns(
                runs, ResetTraverseVec{vec, n}, RunTraverseVec{vec, sink});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "iter_bidi_traverse", "std_vector",
                n, "iterator_traversal", runs, vec_ns, kit::Counters{}});

            std::forward_list<int> fwd;
            double fwd_ns = kit::median_ns(
                runs, ResetTraverseFwd{fwd, n}, RunTraverseFwd{fwd, sink});
            writer.row(kit::BenchRow{
                "team7", "dll_cmp", "iter_bidi_traverse", "std_forward_list",
                n, "iterator_traversal", runs, fwd_ns, kit::Counters{}});
        }
    }

    std::cout << "Wrote benchmark results to " << csv_path << "\n";
    return 0;
}
