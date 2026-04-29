#pragma once
#include <vector>

std::vector<int> parallel_kway_merge_sort(const std::vector<int>& input,
                                          int num_runs,
                                          int num_threads,
                                          double* sort_time = nullptr,
                                          double* merge_time = nullptr,
                                          std::vector<size_t>* balance_stats = nullptr);