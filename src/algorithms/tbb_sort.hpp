#pragma once
#include <vector>
#ifdef HAS_TBB
#include <tbb/parallel_sort.h>
inline std::vector<int> tbb_parallel_sort(const std::vector<int>& input) {
    std::vector<int> res = input;
    tbb::parallel_sort(res.begin(), res.end());
    return res;
}
#endif