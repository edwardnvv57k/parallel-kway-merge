#pragma once
#include <vector>
#include <random>

inline std::vector<int> generate_random_array(size_t size, unsigned seed = 42) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, 1e9);
    std::vector<int> arr(size);
    for (auto& x : arr) x = dist(rng);
    return arr;
}