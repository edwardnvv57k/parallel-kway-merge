#include "kway_merge.hpp"
#include "winner_tree.hpp"
#include "splitter.hpp"
#include <pthread.h>
#include <cstring>
#include <algorithm>
#include <limits>

struct MergeWork {
    const std::vector<std::vector<int>>* runs;
    int lo_val, hi_val;
    bool is_last;
    int* output;
    size_t output_size;
    std::vector<std::pair<const int*, const int*>> slices;
};

static void merge_two_runs(const int* a_begin, const int* a_end,
                          const int* b_begin, const int* b_end,
                          int* out) {
    while (a_begin < a_end && b_begin < b_end) {
        if (*a_begin <= *b_begin) *out++ = *a_begin++;
        else *out++ = *b_begin++;
    }
    while (a_begin < a_end) *out++ = *a_begin++;
    while (b_begin < b_end) *out++ = *b_begin++;
}

static void winner_tree_merge(const std::vector<std::pair<const int*, const int*>>& slices, int* out) {
    int K = slices.size();
    
    int non_empty = 0;
    int last_idx = -1;
    for (int i = 0; i < K; ++i) {
        if (slices[i].first != slices[i].second) {
            non_empty++;
            last_idx = i;
        }
    }
    
    if (non_empty == 0) return;
    if (non_empty == 1) {
        auto [lo, hi] = slices[last_idx];
        memcpy(out, lo, (hi - lo) * sizeof(int));
        return;
    }
    
    if (non_empty == 2) {
        int idx0 = -1, idx1 = -1;
        for (int i = 0; i < K; ++i) {
            if (slices[i].first != slices[i].second) {
                if (idx0 == -1) idx0 = i;
                else idx1 = i;
            }
        }
        merge_two_runs(slices[idx0].first, slices[idx0].second,
                      slices[idx1].first, slices[idx1].second, out);
        return;
    }
    
    std::vector<const int*> ptr(K), fin(K);
    std::vector<int> heads(K, WinnerTree<int>::INF);
    
    for (int i = 0; i < K; ++i) {
        ptr[i] = slices[i].first;
        fin[i] = slices[i].second;
        if (ptr[i] != fin[i]) heads[i] = *ptr[i];
    }
    
    WinnerTree<int> wt;
    wt.init(K, heads);
    
    while (!wt.empty()) {
        int r = wt.winner();
        *out++ = *ptr[r]++;
        wt.val[r] = (ptr[r] != fin[r]) ? *ptr[r] : WinnerTree<int>::INF;
        wt.update(r);
    }
}

static void* merge_worker(void* arg) {
    auto* w = static_cast<MergeWork*>(arg);
    const auto& runs = *w->runs;
    int K = runs.size();
    
    w->slices.resize(K);
    size_t total = 0;
    
    for (int r = 0; r < K; ++r) {
        const int* beg = runs[r].data();
        const int* end = beg + runs[r].size();
        const int* lo = std::lower_bound(beg, end, w->lo_val);
        const int* hi = w->is_last ? end : std::lower_bound(lo, end, w->hi_val);
        w->slices[r] = {lo, hi};
        total += (hi - lo);
    }
    
    w->output_size = total;
    if (total == 0) return nullptr;
    
    winner_tree_merge(w->slices, w->output);
    return nullptr;
}

std::vector<int> parallel_kway_merge(std::vector<std::vector<int>>& runs,
                                     int num_threads,
                                     std::vector<size_t>* balance_stats) {
    if (runs.empty()) return {};
    if (runs.size() == 1) return runs[0];
    
    size_t total = 0;
    for (auto& r : runs) total += r.size();
    if (total == 0) return {};
    
    auto splitters = select_splitters(runs, num_threads - 1);
    int actual_threads = std::min(num_threads, (int)splitters.size() + 1);
    
    const int NEG_INF = std::numeric_limits<int>::min();
    
    std::vector<MergeWork> works(actual_threads);
    std::vector<pthread_t> tids(actual_threads);
    std::vector<int> result(total);
    
    size_t chunk_size = total / actual_threads;
    size_t offset = 0;
    
    for (int t = 0; t < actual_threads; ++t) {
        auto& w = works[t];
        w.runs = &runs;
        w.lo_val = (t == 0) ? NEG_INF : splitters[t-1];
        w.hi_val = (t < actual_threads-1) ? splitters[t] : 0;
        w.is_last = (t == actual_threads-1);
        w.output = result.data() + offset;
        
        offset += chunk_size;
        
        pthread_create(&tids[t], nullptr, merge_worker, &w);
    }
    
    for (int t = 0; t < actual_threads; ++t) {
        pthread_join(tids[t], nullptr);
    }
    
    if (balance_stats) {
        balance_stats->clear();
        for (int t = 0; t < actual_threads; ++t) {
            balance_stats->push_back(works[t].output_size);
        }
    }
    
    size_t actual_offset = 0;
    for (int t = 0; t < actual_threads; ++t) {
        if (works[t].output_size > 0 && works[t].output != result.data() + actual_offset) {
            memmove(result.data() + actual_offset, works[t].output,
                    works[t].output_size * sizeof(int));
        }
        actual_offset += works[t].output_size;
    }
    
    result.resize(actual_offset);
    return result;
}