#include "parallel_worklist_sort.hpp"
#include <algorithm>
#include <iostream>
#include <map>
#include <pthread.h>
#include <queue>
#include <thread>
#include <utility>
#include <vector>
using namespace std;

MergeResult *build(Worklist &wl, int *A, int *B, int *orig_arr, ll l, ll r) {
    MergeResult *merge_result = new MergeResult();
    merge_result->first = l;
    merge_result->last = r;
    merge_result->mid = (l + r) / 2;

    merge_result->done_left = l;
    merge_result->done_right = merge_result->mid + 1;

    merge_result->ready = false;
    merge_result->done = false;
    merge_result->num_threads_working = 0;

    merge_result->source_array = A;
    merge_result->merge_array = B;

    wl.status[{l, r}] = merge_result;

    if (r - l + 1 <= CHUNKSIZE && B == orig_arr) {
        wl.sort_queue.push({l, r});
        merge_result->source_array = B;
        return merge_result;
    }

    auto left = build(wl, B, A, orig_arr, l, merge_result->mid);
    auto right = build(wl, B, A, orig_arr, merge_result->mid + 1, r);

    merge_result->dep_left = {l, merge_result->mid};
    merge_result->dep_right = {merge_result->mid + 1, r};

    left->parent = {l, r};
    right->parent = {l, r};

    return merge_result;
}

void *worker_thread(void *arg);
void *worker_thread_nonparallel(void *arg);

void parallel_worklist_sort(std::vector<int> &input, int num_threads) {
    // recursively split the array.
    // at the final level where subarray size is greater than chunk size, create
    // MergeResult objects for each of them, and add them to the sort_queue.
    // the start the worker threads
    // cout << "Parallel worklist sort started\n";
    ll n = input.size();
    if (n == 0)
        return;

    // Allocate temp buffer
    int *A = input.data();
    int *B = new int[n];

    // Init worklist
    Worklist worklist;
    pthread_mutex_init(&worklist.lock, NULL);

    MergeResult *root = build(worklist, A, B, A, 0, n - 1);
    worklist.root = root;

    // root has no parent
    root->parent = {-1, -1};

    // Launch threads
    std::vector<pthread_t> threads(num_threads);

    for (int i = 0; i < num_threads; i++) {
        // pthread_create(&threads[i], NULL, worker_thread_nonparallel,
        // &worklist);
        pthread_create(&threads[i], NULL, worker_thread, &worklist);
    }

    // Join threads
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    // If root wrote into B, copy back
    if (root->merge_array == B) {
        // final result is in B → copy once
        std::copy(B, B + n, A);
    }
    pthread_mutex_destroy(&worklist.lock);
    delete[] B;
}

// ll upper_bound_idx(int *arr, ll l, ll r, int val) {
//     ll ans = l - 1;
//     while (l < r) {
//         ll mid = (l + r + 1) / 2;
//         if (arr[mid] <= val) {
//             ans = mid;
//             l = mid;
//         } else {
//             r = mid - 1;
//         }
//     }
//     return ans;
// }
ll upper_bound_idx(int *arr, ll l, ll r, int val) {
    ll ans = l - 1;
    while (l <= r) {
        ll mid = (l + r) / 2;
        if (arr[mid] <= val) {
            ans = mid;
            l = mid + 1;
        } else {
            r = mid - 1;
        }
    }
    return ans;
}

void *worker_thread_nonparallel(void *arg) {
    // cout << "Worker thread started\n";
    Worklist *worklist = (Worklist *)arg;
    while (true) {
        pthread_mutex_lock(&worklist->lock);
        // cout << "got lock\n";
        // STEP 1: try sort work

        if (!worklist->sort_queue.empty()) {
            auto task = worklist->sort_queue.front();
            worklist->sort_queue.pop();
            MergeResult *merge_result = worklist->status[task];

            pthread_mutex_unlock(&worklist->lock);
            // cout << "Sorting from " << task.first << ", " << task.second
            //      << "\n";

            sort(merge_result->source_array + merge_result->first,
                 merge_result->source_array + merge_result->last + 1);

            // cout << "Sorting done from " << task.first << ", " << task.second
            //      << "\n";

            pthread_mutex_lock(&worklist->lock);

            merge_result->done = true;

            // notify parent
            if (merge_result->parent.first != -1) {
                MergeResult *parent = worklist->status[merge_result->parent];

                if (!parent->ready &&
                    worklist->status[parent->dep_left]->done &&
                    worklist->status[parent->dep_right]->done) {
                    parent->ready = true;
                    worklist->merge_queue.push(merge_result->parent);
                }
            }
            pthread_mutex_unlock(&worklist->lock);

            continue;
        }

        // STEP 2: try merge work
        if (worklist->merge_queue.empty()) {
            // termination check
            if (worklist->root->done) {
                pthread_mutex_unlock(&worklist->lock);
                return 0;
            }

            pthread_mutex_unlock(&worklist->lock);
            // cout << "sleeping\n";
            this_thread::sleep_for(chrono::milliseconds(1));
            continue;
        }

        auto task = worklist->merge_queue.front();
        worklist->merge_queue.pop();
        pthread_mutex_unlock(&worklist->lock);

        MergeResult *merge_result = worklist->status[task];

        ll l = merge_result->done_left;
        ll r = merge_result->done_right;

        ll left_chunk_end = merge_result->mid;

        int *A = merge_result->source_array;

        ll right_idx = merge_result->last;

        // STEP 3: merge
        int *B = merge_result->merge_array;

        ll i = l, j = r;
        ll k = merge_result->first;

        while (i <= left_chunk_end && j <= right_idx) {
            if (A[i] <= A[j])
                B[k++] = A[i++];
            else
                B[k++] = A[j++];
        }

        while (i <= left_chunk_end)
            B[k++] = A[i++];
        while (j <= right_idx)
            B[k++] = A[j++];

        // STEP 4: finalize
        pthread_mutex_lock(&worklist->lock);
        merge_result->done = true;

        if (merge_result->parent.first != -1) {
            MergeResult *parent = worklist->status[merge_result->parent];

            if (!parent->ready && worklist->status[parent->dep_left]->done &&
                worklist->status[parent->dep_right]->done) {
                parent->ready = true;
                worklist->merge_queue.push(merge_result->parent);
            }
        }

        pthread_mutex_unlock(&worklist->lock);
    }
}

// It does this in a while loop:
// first part is the individual sequential sorting.
// It acquires the lock.
// It checks if sort_queue is not empty, and if so pops an element.
//     It releases lock.
//     It sorts the acquired array sequentially
//     It acquires lock.
//     It sets it's merge result status to done.
//     It checks if it's parent's left and right deps are both done, and if so
//     adds it to the merge queue after setting its ready to true. It releases
//     lock.
// If the sort_queue was empty, it peeks at merge_queue
//     If it is empty, it first checks if the whole array is sorted, and if so
//     it exits. Otherwise, it releases the lock, sleeps for a short time (maybe
//     1ms) and reaquires the lock and checks if merge_queue is still empty.
//     once merge_queue contains an element, It chooses an element x at index
//     done_left + CHUNK_SIZE, or mid-1, whichever is smaller. Then it tries to
//     find index of the last element less than or equal to x in the right
//     subarray. If that index - done_right is more than chunk size, the it
//     chooses x from the right subarray and tries again.
//     once it decides on the range of elements it is gonna merge from the left
//     and right subarrays, it updates the status of that merge result, updating
//     done_left, done_right and incrementing num_threads_working.
//     It releases the lock.
//     It starts merging its elements.
//     once done merging, it acquires lock again.
//     It decrements num_threads_working. If it is 0 and done_left = mid+1 and
//     done_right = last + 1, it adds parent to merge_queue and sets done to
//     true. If both done_left and done_right of parent are done, it sets
//     parent's ready to true.
//     It releases the lock.
void *worker_thread(void *arg) {
    // cout << "Worker thread started\n";
    Worklist *worklist = (Worklist *)arg;
    while (true) {
        pthread_mutex_lock(&worklist->lock);
        // cout << "got lock\n";
        // STEP 1: try sort work

        if (!worklist->sort_queue.empty()) {
            auto task = worklist->sort_queue.front();
            worklist->sort_queue.pop();
            MergeResult *merge_result = worklist->status[task];

            pthread_mutex_unlock(&worklist->lock);
            // cout << "Sorting from " << task.first << ", " << task.second
            //      << "\n";

            sort(merge_result->source_array + merge_result->first,
                 merge_result->source_array + merge_result->last + 1);

            // cout << "Sorting done from " << task.first << ", " << task.second
            //      << "\n";

            pthread_mutex_lock(&worklist->lock);

            merge_result->done = true;

            // notify parent
            if (merge_result->parent.first != -1) {
                MergeResult *parent = worklist->status[merge_result->parent];

                if (!parent->ready &&
                    worklist->status[parent->dep_left]->done &&
                    worklist->status[parent->dep_right]->done) {
                    parent->ready = true;
                    worklist->merge_queue.push(merge_result->parent);
                }
            }
            pthread_mutex_unlock(&worklist->lock);

            continue;
        }

        // STEP 2: try merge work
        if (worklist->merge_queue.empty()) {
            // termination check
            if (worklist->root->done) {
                pthread_mutex_unlock(&worklist->lock);
                return 0;
            }

            pthread_mutex_unlock(&worklist->lock);
            // cout << "sleeping\n";
            this_thread::sleep_for(chrono::milliseconds(1));
            continue;
        }

        auto task = worklist->merge_queue.front();

        MergeResult *merge_result = worklist->status[task];

        if (!merge_result->ready) {
            pthread_mutex_unlock(&worklist->lock);
            cout << "Unreachable: enqueued but not ready\n";
            continue;
        }

        if (merge_result->done_left > merge_result->mid &&
            merge_result->done_right > merge_result->last) {
            worklist->merge_queue.pop();
            pthread_mutex_unlock(&worklist->lock);
            // cout << "fully claimed\n";
            continue;
        }

        ll l = merge_result->done_left;
        ll r = merge_result->done_right;

        // cout << "Merging (" << task.first << ", " << task.second
        //      << ") with l,r = (" << l << ", " << r << ")\n";

        ll left_chunk_end = min(l + CHUNKSIZE - 1, merge_result->mid);

        int *A = merge_result->source_array;

        int x = A[left_chunk_end];

        ll right_idx =
            // upper_bound_idx(A, merge_result->mid + 1, merge_result->last, x);
            upper_bound_idx(A, r, merge_result->last, x);

        if ((right_idx - r + 1 > CHUNKSIZE) || l == merge_result->mid + 1) {
            // cout << "flipping\n";
            // flip strategy: take from right
            ll right_chunk_end = min(r + CHUNKSIZE - 1, merge_result->last);
            int y = A[right_chunk_end];

            ll left_idx = upper_bound_idx(A, l, merge_result->mid, y);

            left_chunk_end = left_idx;
            right_idx = right_chunk_end;
            x = y;
        }

        // cout << "x = " << x << ", left_chunk_end = " << left_chunk_end
        //      << ", right_idx = " << right_idx << "\n";

        merge_result->done_left = left_chunk_end + 1;
        merge_result->done_right = right_idx + 1;
        merge_result->num_threads_working++;

        pthread_mutex_unlock(&worklist->lock);

        // STEP 3: merge
        int *B = merge_result->merge_array;

        ll i = l, j = r;
        ll k = l + r - merge_result->mid - 1;

        while (i <= left_chunk_end && j <= right_idx) {
            if (A[i] <= A[j])
                B[k++] = A[i++];
            else
                B[k++] = A[j++];
        }

        while (i <= left_chunk_end)
            B[k++] = A[i++];
        while (j <= right_idx)
            B[k++] = A[j++];

        // STEP 4: finalize
        pthread_mutex_lock(&worklist->lock);
        merge_result->num_threads_working--;
        if (merge_result->num_threads_working == 0 &&
            merge_result->done_left > merge_result->mid &&
            merge_result->done_right > merge_result->last) {
            merge_result->done = true;

            if (merge_result->parent.first != -1) {
                MergeResult *parent = worklist->status[merge_result->parent];

                if (!parent->ready &&
                    worklist->status[parent->dep_left]->done &&
                    worklist->status[parent->dep_right]->done) {
                    parent->ready = true;
                    worklist->merge_queue.push(merge_result->parent);
                }
            }
        }

        pthread_mutex_unlock(&worklist->lock);
    }
}
