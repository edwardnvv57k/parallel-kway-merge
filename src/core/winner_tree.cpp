#include "winner_tree.hpp"

template<typename T>
void WinnerTree<T>::init(int K, const std::vector<T>& heads) {
    n = 1;
    while (n < K) n <<= 1;
    tree.assign(2 * n, 0);
    val.assign(n, INF);
    for (int i = 0; i < K; ++i) val[i] = heads[i];
    for (int i = 0; i < n; ++i) tree[n + i] = i;
    for (int i = n - 1; i >= 1; --i) {
        int l = tree[2*i], r = tree[2*i+1];
        tree[i] = (val[l] <= val[r]) ? l : r;
    }
}

template<typename T>
void WinnerTree<T>::update(int run) {
    for (int i = (n + run) >> 1; i >= 1; i >>= 1) {
        int l = tree[2*i], r = tree[2*i+1];
        tree[i] = (val[l] <= val[r]) ? l : r;
    }
}

template<typename T>
int WinnerTree<T>::winner() const { 
    return tree[1]; 
}

template<typename T>
bool WinnerTree<T>::empty() const { 
    return val[tree[1]] == INF; 
}

// Explicit template instantiation for int
template class WinnerTree<int>;