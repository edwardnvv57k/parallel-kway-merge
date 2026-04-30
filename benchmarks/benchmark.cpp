#include <iostream>
#include <iomanip>
#include <vector>
#include <cstring>
#include <cstdlib>
#include "../src/algorithms/parallel_kway_sort.hpp"
#include "../src/algorithms/parallel_worklist_sort.hpp"
#include "../src/algorithms/std_sort.hpp"
#ifdef HAS_TBB
#include "../src/algorithms/tbb_sort.hpp"
#endif
#include "../src/utils/data_gen.hpp"
#include "../src/utils/timer.hpp"
#include "../src/utils/verifier.hpp"

int main(int argc, char* argv[]) {
    size_t size = 100000000;
    int runs = 16, threads = 16;
    ll chunk_size = CHUNKSIZE;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--size") == 0 && i+1 < argc) size = std::stoul(argv[++i]);
        else if (strcmp(argv[i], "--runs") == 0 && i+1 < argc) runs = std::stoi(argv[++i]);
        else if (strcmp(argv[i], "--threads") == 0 && i+1 < argc) threads = std::stoi(argv[++i]);
        else if (strcmp(argv[i], "--chunksize") == 0 && i+1 < argc) chunk_size= std::stoi(argv[++i]);
    }
    std::cout << "Size: " << size << " (" << (size*sizeof(int))/(1024*1024) << " MB)\n";
    auto input = generate_random_array(size);

    auto input_ref = input;
    Timer t;
    std_sort(input_ref);
    double seq_ms = t.elapsed_ms();
    std::cout << "std::sort: " << seq_ms << " ms\n";

    auto input_k_way = input;
    t.reset();
    auto result = parallel_kway_merge_sort(input_k_way, runs, threads);
    double kway_ms = t.elapsed_ms();
    if (!verify(result, input_ref, "K-way")) return 1;
    std::cout << "K-way (runs=" << runs << ", thr=" << threads << "): " << kway_ms << " ms\n";
    std::cout << "Speedup vs std::sort: " << seq_ms / kway_ms << "x\n";

    auto input_worklist = input;
    t.reset();
    parallel_worklist_sort(input_worklist, threads, chunk_size);
    double worklist_ms = t.elapsed_ms();
    if (!verify(input_worklist, input_ref, "worklist")) return 1;
    std::cout << "worklist (thr=" << threads << "): " << worklist_ms << " ms\n";
    std::cout << "Speedup vs std::sort: " << seq_ms / worklist_ms << "x\n";

#ifdef HAS_TBB
    auto input_tbb = input;
    t.reset();
    tbb_parallel_sort(input_tbb);
    double tbb_ms = t.elapsed_ms();
    if (!verify(input_tbb, input_ref, "TBB")) return 1;
    std::cout << "tbb::parallel_sort: " << tbb_ms << " ms\n";
    std::cout << "K-way Speedup vs TBB: " << tbb_ms / kway_ms << "x\n";
    std::cout << "worklist Speedup vs TBB: " << tbb_ms / worklist_ms << "x\n";
    std::cerr << seq_ms << "\n";
    std::cerr << tbb_ms << "\n";
    std::cerr << kway_ms << "\n";
    std::cerr << worklist_ms << "\n";
#endif
    return 0;
}
