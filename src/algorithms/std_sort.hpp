#pragma once
#include <vector>
#include <algorithm>

inline std::vector<int> std_sort(const std::vector<int>& input) {
    std::vector<int> res = input;
    std::sort(res.begin(), res.end());
    return res;
}