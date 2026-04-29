#pragma once
#include <vector>
#include <limits>

template<typename T>
struct WinnerTree {
    static constexpr T INF = std::numeric_limits<T>::max();
    int n;
    std::vector<int> tree;
    std::vector<T> val;

    void init(int K, const std::vector<T>& heads);
    void update(int run);
    int winner() const;
    bool empty() const;
};