#pragma once
#include <vector>
#ifdef HAS_TBB
#include <tbb/parallel_sort.h>
inline void tbb_parallel_sort(std::vector<int>& input) {
    tbb::parallel_sort(input.begin(), input.end());
}
#endif
