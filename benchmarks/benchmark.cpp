#include <iostream>
#include <iomanip>
#include <vector>
#include <cstring>
#include <cstdlib>
#include "../src/algorithms/parallel_kway_sort.hpp"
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
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--size") == 0 && i+1 < argc) size = std::stoul(argv[++i]);
        else if (strcmp(argv[i], "--runs") == 0 && i+1 < argc) runs = std::stoi(argv[++i]);
        else if (strcmp(argv[i], "--threads") == 0 && i+1 < argc) threads = std::stoi(argv[++i]);
    }
    std::cout << "Size: " << size << " (" << (size*sizeof(int))/(1024*1024) << " MB)\n";
    auto input = generate_random_array(size);
    auto expected = std_sort(input);
    std::cout << "Reference computed.\n";

    Timer t;
    auto seq = std_sort(input);
    double seq_ms = t.elapsed_ms();
    std::cout << "std::sort: " << seq_ms << " ms\n";

    t.reset();
    auto result = parallel_kway_merge_sort(input, runs, threads);
    double kway_ms = t.elapsed_ms();
    if (!verify(result, expected, "K-way")) return 1;
    std::cout << "K-way (runs=" << runs << ", thr=" << threads << "): " << kway_ms << " ms\n";
    std::cout << "Speedup vs std::sort: " << seq_ms / kway_ms << "x\n";

#ifdef HAS_TBB
    t.reset();
    auto tbb_res = tbb_parallel_sort(input);
    double tbb_ms = t.elapsed_ms();
    if (!verify(tbb_res, expected, "TBB")) return 1;
    std::cout << "tbb::parallel_sort: " << tbb_ms << " ms\n";
    std::cout << "Speedup vs TBB: " << tbb_ms / kway_ms << "x\n";
#endif
    return 0;
}