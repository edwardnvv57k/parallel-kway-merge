#include <map>
#include <pthread.h>
#include <queue>
#include <utility>
typedef long long ll;

using namespace std;

// the sub-arrays that are sorted sequentially have to be >= this, and the
// chunks that are taken out of the lists being merged have to be <= this. i.e,
// both the left and right chunk have to be within this bound. If the choice of
// left chunk causes right one to be larger, we just choose an element in the
// right sub-array to ensure left chunk will be smaller.
const ll CHUNKSIZE = 100000;

class MergeResult {
  public:
    ll first;
    ll last;
    ll mid;
    ll done_left;
    ll done_right;
    // ready is true only if dep_left and dep_right are done. A thread can start
    // working on this subarray only if it is ready.
    bool ready;
    bool done;
    pair<ll, ll> dep_left;
    pair<ll, ll> dep_right;
    pair<ll, ll> parent;
    // One of these is the data of the vector and the other is a temporary array
    // of the same size. These are swapped around as merges are done to ensure
    // there is zero unnecessary swapping of elements. In the end, if the sorted
    // array ends up in the temp array, just make the vector's data to point to
    // the temp array instead.
    int *source_array;
    int *merge_array;
    // when a thread starts working on this, it increments this, and when its
    // done, it decrements it. If this becomes 0 when it decrements, and
    // done_left = mid+1 and done_right = last+1, it adds parent to merge_queue
    // and sets done to true. If both done_left and done_right of parent are
    // done, it sets parent's ready to true.
    int num_threads_working;
};

class Worklist {
  public:
    pthread_mutex_t lock; // coarse grained lock
    queue<pair<ll, ll>> sort_queue;
    queue<pair<ll, ll>> merge_queue;
    map<pair<ll, ll>, MergeResult *> status;
    MergeResult *root;
    ll chunk_size;
};

MergeResult *build(Worklist &wl, int *A, int *B, int *orig_arr, ll l, ll r);

void parallel_worklist_sort(std::vector<int> &input, int num_threads,
                            ll chunk_size = CHUNKSIZE);
