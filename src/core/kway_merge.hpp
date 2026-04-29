#pragma once
#include <vector>
#include <cstddef>

std::vector<int> parallel_kway_merge(std::vector<std::vector<int>>& runs,
                                     int num_threads,
                                     std::vector<size_t>* balance_stats = nullptr);