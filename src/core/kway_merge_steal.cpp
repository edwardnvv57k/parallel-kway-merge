#include "kway_merge_steal.hpp"
#include "winner_tree.hpp"
#include <pthread.h>
#include <algorithm>
#include <atomic>
#include <vector>
#include <deque>
#include <mutex>
#include <thread>
#include <cstring>

struct MergeChunk {
    std::vector<std::pair<const int*, const int*>> slices;
    int* output;
    size_t size;
    
    MergeChunk() : output(nullptr), size(0) {}
    MergeChunk(MergeChunk&& other) noexcept 
        : slices(std::move(other.slices)), output(other.output), size(other.size) {
        other.output = nullptr;
        other.size = 0;
    }
    
    MergeChunk& operator=(MergeChunk&& other) noexcept {
        if (this != &other) {
            slices = std::move(other.slices);
            output = other.output;
            size = other.size;
            other.output = nullptr;
            other.size = 0;
        }
        return *this;
    }
    
    MergeChunk(const MergeChunk&) = delete;
    MergeChunk& operator=(const MergeChunk&) = delete;
};

struct WorkQueue {
    std::deque<MergeChunk> deque;
    std::mutex mutex;
    
    void push_front(MergeChunk&& chunk) {
        std::lock_guard<std::mutex> lock(mutex);
        deque.push_front(std::move(chunk));
    }
    
    void push_back(MergeChunk&& chunk) {
        std::lock_guard<std::mutex> lock(mutex);
        deque.push_back(std::move(chunk));
    }
    
    bool pop_front(MergeChunk& chunk) {
        std::lock_guard<std::mutex> lock(mutex);
        if (deque.empty()) return false;
        chunk = std::move(deque.front());
        deque.pop_front();
        return true;
    }
    
    bool pop_back(MergeChunk& chunk) {
        std::lock_guard<std::mutex> lock(mutex);
        if (deque.empty()) return false;
        chunk = std::move(deque.back());
        deque.pop_back();
        return true;
    }
    
    bool steal(MergeChunk& chunk) {
        return pop_back(chunk);
    }
};

struct Worker {
    WorkQueue queue;
    std::atomic<bool> active{true};
    std::atomic<size_t> work_done{0};
    pthread_t thread;
    int id;
};

static std::vector<Worker*> g_workers;
static std::mutex g_workers_mutex;
static std::atomic<int> g_remaining_tasks{0};

static void merge_chunk(MergeChunk& chunk) {
    const auto& slices = chunk.slices;
    int* out = chunk.output;
    
    int K = slices.size();
    int non_empty = 0;
    int last_non_empty = -1;
    
    for (int i = 0; i < K; ++i) {
        if (slices[i].first != slices[i].second) {
            non_empty++;
            last_non_empty = i;
        }
    }
    
    if (non_empty == 0) return;
    
    if (non_empty == 1) {
        auto [lo, hi] = slices[last_non_empty];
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
        
        const int* a = slices[idx0].first;
        const int* a_end = slices[idx0].second;
        const int* b = slices[idx1].first;
        const int* b_end = slices[idx1].second;
        
        while (a < a_end && b < b_end) {
            *out++ = (*a <= *b) ? *a++ : *b++;
        }
        while (a < a_end) *out++ = *a++;
        while (b < b_end) *out++ = *b++;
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

static void split_merge_recursive(
    const std::vector<std::pair<const int*, const int*>>& slices,
    int* output,
    size_t total_size,
    WorkQueue& queue,
    int depth = 0) {
    
    int non_empty = 0;
    for (auto& s : slices) {
        if (s.first != s.second) non_empty++;
    }
    
    if (non_empty <= 2 || total_size < 16384 || depth >= 4) {
        MergeChunk chunk;
        chunk.slices = slices;
        chunk.output = output;
        chunk.size = total_size;
        queue.push_back(std::move(chunk));
        g_remaining_tasks.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    
    std::vector<int> pivots;
    pivots.reserve(non_empty);
    
    for (auto& s : slices) {
        if (s.first != s.second) {
            size_t len = s.second - s.first;
            pivots.push_back(s.first[len / 2]);
        }
    }
    
    std::nth_element(pivots.begin(), pivots.begin() + pivots.size() / 2, pivots.end());
    int median = pivots[pivots.size() / 2];
    
    std::vector<std::pair<const int*, const int*>> left_slices, right_slices;
    left_slices.reserve(slices.size());
    right_slices.reserve(slices.size());
    
    size_t left_size = 0, right_size = 0;
    
    for (auto& s : slices) {
        const int* lo = s.first;
        const int* hi = s.second;
        
        if (lo == hi) {
            left_slices.emplace_back(lo, hi);
            right_slices.emplace_back(lo, hi);
            continue;
        }
        
        const int* mid = std::upper_bound(lo, hi, median);
        
        left_slices.emplace_back(lo, mid);
        right_slices.emplace_back(mid, hi);
        
        left_size += (mid - lo);
        right_size += (hi - mid);
    }
    
    split_merge_recursive(left_slices, output, left_size, queue, depth + 1);
    split_merge_recursive(right_slices, output + left_size, right_size, queue, depth + 1);
}

static void* worker_main(void* arg) {
    Worker* self = static_cast<Worker*>(arg);
    MergeChunk my_work;
    
    while (true) {
        if (self->queue.pop_front(my_work)) {
            merge_chunk(my_work);
            self->work_done.fetch_add(my_work.size, std::memory_order_relaxed);
            int remaining = g_remaining_tasks.fetch_sub(1, std::memory_order_relaxed) - 1;
            if (remaining == 0) {
                break;
            }
            continue;
        }
        
        bool stole = false;
        static std::atomic<unsigned int> seed{0};
        unsigned int my_seed = seed.fetch_add(1, std::memory_order_relaxed);
        
        for (int attempt = 0; attempt < (int)g_workers.size() * 2; ++attempt) {
            int victim_id = (my_seed + attempt) % g_workers.size();
            
            if (victim_id == self->id) continue;
            
            Worker* victim = g_workers[victim_id];
            if (victim && victim->active.load(std::memory_order_relaxed)) {
                if (victim->queue.steal(my_work)) {
                    merge_chunk(my_work);
                    self->work_done.fetch_add(my_work.size, std::memory_order_relaxed);
                    int remaining = g_remaining_tasks.fetch_sub(1, std::memory_order_relaxed) - 1;
                    if (remaining == 0) {
                        stole = true;
                        break;
                    }
                    stole = true;
                    break;
                }
            }
        }
        
        if (!stole) {
            bool all_done = (g_remaining_tasks.load(std::memory_order_acquire) == 0);
            if (all_done) {
                break;
            }
            sched_yield();
        }
    }
    
    return nullptr;
}

std::vector<int> parallel_kway_merge_workstealing(
    std::vector<std::vector<int>>& runs,
    int num_threads,
    std::vector<size_t>* balance_stats) {
    
    if (runs.empty()) return {};
    if (runs.size() == 1) return runs[0];
    
    size_t total = 0;
    for (auto& r : runs) total += r.size();
    if (total == 0) return {};
    
    std::vector<std::pair<const int*, const int*>> slices;
    slices.reserve(runs.size());
    for (auto& r : runs) {
        if (!r.empty()) {
            slices.emplace_back(r.data(), r.data() + r.size());
        }
    }
    
    if (slices.size() == 1) {
        return std::vector<int>(slices[0].first, slices[0].second);
    }
    
    std::vector<int> result(total);
    
    int actual_threads = std::min(num_threads, (int)std::thread::hardware_concurrency());
    actual_threads = std::max(1, actual_threads);
    
    std::vector<Worker> workers(actual_threads);
    
    {
        std::lock_guard<std::mutex> lock(g_workers_mutex);
        g_workers.clear();
        g_workers.reserve(actual_threads);
        for (int i = 0; i < actual_threads; ++i) {
            workers[i].id = i;
            g_workers.push_back(&workers[i]);
        }
    }
    
    g_remaining_tasks.store(0, std::memory_order_relaxed);
    
    WorkQueue initial_queue;
    split_merge_recursive(slices, result.data(), total, initial_queue, 0);
    
    int idx = 0;
    MergeChunk chunk;
    while (initial_queue.pop_front(chunk)) {
        workers[idx % actual_threads].queue.push_back(std::move(chunk));
        idx++;
    }
    
    for (int i = 0; i < actual_threads; ++i) {
        workers[i].active.store(true, std::memory_order_relaxed);
        pthread_create(&workers[i].thread, nullptr, worker_main, &workers[i]);
    }
    
    for (int i = 0; i < actual_threads; ++i) {
        pthread_join(workers[i].thread, nullptr);
    }
    
    if (balance_stats) {
        balance_stats->clear();
        for (auto& worker : workers) {
            balance_stats->push_back(worker.work_done.load());
        }
    }
    
    return result;
}