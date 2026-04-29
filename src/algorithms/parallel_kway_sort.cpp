#include "parallel_kway_sort.hpp"
#include "../core/kway_merge.hpp"
#include <thread>
#include <pthread.h>
#include <algorithm>
#include <chrono>

std::vector<int> parallel_kway_merge_sort(const std::vector<int>& input,
                                          int num_runs,
                                          int num_threads,
                                          double* sort_time,
                                          double* merge_time,
                                          std::vector<size_t>* balance_stats) {
    if (input.size() <= 1) return input;
    int hw = std::thread::hardware_concurrency();
    num_threads = std::min(num_threads, hw);
    num_runs = std::min(num_runs, hw);
    // split
    std::vector<std::vector<int>> runs(num_runs);
    size_t chunk = input.size() / num_runs;
    size_t rem = input.size() % num_runs;
    size_t start = 0;
    for (int r = 0; r < num_runs; ++r) {
        size_t end = start + chunk + (r < (int)rem ? 1 : 0);
        runs[r].assign(input.begin() + start, input.begin() + end);
        start = end;
    }
    // sort runs in parallel
    auto sort_start = std::chrono::high_resolution_clock::now();
    std::vector<pthread_t> sort_tids(num_runs);
    auto sort_fn = [](void* arg) -> void* {
        auto* vec = static_cast<std::vector<int>*>(arg);
        std::sort(vec->begin(), vec->end());
        return nullptr;
    };
    for (int r = 0; r < num_runs; ++r)
        pthread_create(&sort_tids[r], nullptr, sort_fn, &runs[r]);
    for (int r = 0; r < num_runs; ++r)
        pthread_join(sort_tids[r], nullptr);
    auto sort_end = std::chrono::high_resolution_clock::now();
    if (sort_time) *sort_time = std::chrono::duration<double, std::milli>(sort_end - sort_start).count();
    // merge
    auto merge_start = std::chrono::high_resolution_clock::now();
    auto result = parallel_kway_merge(runs, num_threads, balance_stats);
    auto merge_end = std::chrono::high_resolution_clock::now();
    if (merge_time) *merge_time = std::chrono::duration<double, std::milli>(merge_end - merge_start).count();
    return result;
}