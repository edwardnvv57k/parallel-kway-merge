#pragma once
#include <vector>
#include <climits>

template<typename T>
class WinnerTree {
public:
    static const T INF;
    
    std::vector<int> tree;
    std::vector<T> val;
    int n;
    
    void init(int K, const std::vector<T>& heads);
    void update(int run);
    int winner() const;
    bool empty() const;
};

template<typename T>
const T WinnerTree<T>::INF = INT_MAX;