#include "splitter.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <climits>

std::vector<int> select_splitters(const std::vector<std::vector<int>>& runs, int num_splitters) {
    if (num_splitters <= 0) return {};
    
    const int SAMPLES_PER_RUN = 32;
    std::mt19937 rng(42);
    std::vector<int> pool;
    pool.reserve(runs.size() * SAMPLES_PER_RUN);
    
    for (auto& run : runs) {
        size_t n = run.size();
        if (n == 0) continue;
        size_t s = std::min<size_t>(n, SAMPLES_PER_RUN);
        for (size_t i = 0; i < s; ++i) {
            size_t idx = std::uniform_int_distribution<size_t>(i, n-1)(rng);
            pool.push_back(run[idx]);
        }
    }
    
    if (pool.empty()) return {};
    
    std::sort(pool.begin(), pool.end());
    size_t m = pool.size();
    int p = std::min(num_splitters, (int)m);
    
    std::vector<int> splitters;
    splitters.reserve(p);
    for (int i = 1; i <= p; ++i) {
        size_t idx = static_cast<size_t>(std::llround(i * m / (p+1.0)));
        idx = std::clamp(idx, 0UL, m-1);
        splitters.push_back(pool[idx]);
    }
    
    splitters.erase(std::unique(splitters.begin(), splitters.end()), splitters.end());
    return splitters;
}