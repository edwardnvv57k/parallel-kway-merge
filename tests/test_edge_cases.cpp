#include "../src/algorithms/parallel_kway_sort.hpp"
#include "../src/algorithms/std_sort.hpp"
#include <vector>
#include <iostream>

int main() {
    // empty
    std::vector<int> empty;
    auto res = parallel_kway_merge_sort(empty, 4, 4);
    if (!res.empty()) return 1;
    // single
    std::vector<int> single = {42};
    res = parallel_kway_merge_sort(single, 4, 4);
    if (res != single) return 1;
    // already sorted
    std::vector<int> sorted(10000);
    for (int i=0; i<10000; ++i) sorted[i] = i;
    res = parallel_kway_merge_sort(sorted, 8, 4);
    if (res != sorted) return 1;
    // reverse sorted
    std::vector<int> rev(10000);
    for (int i=0; i<10000; ++i) rev[i] = 10000-i;
    auto expected = rev;
    std_sort(expected);
    res = parallel_kway_merge_sort(rev, 8, 4);
    if (res != expected) return 1;
    // all same
    std::vector<int> same(10000, 42);
    res = parallel_kway_merge_sort(same, 8, 4);
    if (res != same) return 1;
    std::cout << "Edge cases passed.\n";
    return 0;
}
