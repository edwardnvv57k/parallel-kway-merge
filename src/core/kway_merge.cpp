#include "kway_merge.hpp"
#include "winner_tree.hpp"
#include "splitter.hpp"
#include <pthread.h>
#include <cstring>
#include <algorithm>

struct SplitterWork {
    const std::vector<std::vector<int>>* runs;
    int lo_val, hi_val;
    bool is_last;
    std::vector<int> out;
    size_t output_size;
};

static void* splitter_thread_fn(void* arg) {
    auto* w = static_cast<SplitterWork*>(arg);
    const auto& runs = *w->runs;
    int K = runs.size();
    std::vector<std::pair<const int*, const int*>> slices(K);
    for (int r = 0; r < K; ++r) {
        const int* beg = runs[r].data();
        const int* end = beg + runs[r].size();
        const int* lo = std::lower_bound(beg, end, w->lo_val);
        const int* hi = w->is_last ? end : std::lower_bound(lo, end, w->hi_val);
        slices[r] = {lo, hi};
    }
    size_t total = 0;
    for (auto& s : slices) total += (s.second - s.first);
    w->out.resize(total);
    w->output_size = total;
    if (total == 0) return nullptr;
    // fast single run
    int only = -1;
    bool multi = false;
    for (int r = 0; r < K; ++r) {
        if (slices[r].first != slices[r].second) {
            if (only == -1) only = r;
            else { multi = true; break; }
        }
    }
    if (!multi && only != -1) {
        std::copy(slices[only].first, slices[only].second, w->out.begin());
        return nullptr;
    }
    // winner tree
    std::vector<const int*> ptr(K), fin(K);
    std::vector<int> heads(K, WinnerTree<int>::INF);
    for (int r = 0; r < K; ++r) {
        ptr[r] = slices[r].first;
        fin[r] = slices[r].second;
        if (ptr[r] != fin[r]) heads[r] = *ptr[r];
    }
    WinnerTree<int> wt;
    wt.init(K, heads);
    size_t pos = 0;
    while (!wt.empty()) {
        int r = wt.winner();
        w->out[pos++] = *ptr[r];
        ++ptr[r];
        wt.val[r] = (ptr[r] != fin[r]) ? *ptr[r] : WinnerTree<int>::INF;
        wt.update(r);
    }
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
    std::vector<SplitterWork> works(actual_threads);
    std::vector<pthread_t> tids(actual_threads);
    for (int t = 0; t < actual_threads; ++t) {
        auto& w = works[t];
        w.runs = &runs;
        w.lo_val = (t == 0) ? NEG_INF : splitters[t-1];
        w.hi_val = (t < actual_threads-1) ? splitters[t] : int{};
        w.is_last = (t == actual_threads-1);
        pthread_create(&tids[t], nullptr, splitter_thread_fn, &w);
    }
    for (int t = 0; t < actual_threads; ++t)
        pthread_join(tids[t], nullptr);
    if (balance_stats) {
        balance_stats->clear();
        for (int t = 0; t < actual_threads; ++t)
            balance_stats->push_back(works[t].output_size);
    }
    std::vector<int> result(total);
    size_t offset = 0;
    for (int t = 0; t < actual_threads; ++t) {
        if (!works[t].out.empty())
            std::memcpy(result.data() + offset, works[t].out.data(),
                        works[t].out.size() * sizeof(int));
        offset += works[t].out.size();
    }
    return result;
}