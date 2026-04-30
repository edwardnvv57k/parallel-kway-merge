#include "../src/algorithms/parallel_kway_sort.hpp"
#include "../src/algorithms/std_sort.hpp"
#include "../src/utils/data_gen.hpp"
#include "../src/utils/timer.hpp"
#include "../src/utils/verifier.hpp"
#include <iostream>
#include <iomanip>

int main() {
    size_t size = 50'000'000;
    auto data = generate_random_array(size);
    auto expected = data;
    std_sort(expected);
    std::cout << "Scaling study (size=" << size << ")\n";
    std::cout << "Threads\tTime(ms)\tSpeedup\n";
    double ms_first = 0;
    for (int t : {1,2,4,8,16}) {
        Timer timer;
        auto res = parallel_kway_merge_sort(data, 16, t);
        double ms = timer.elapsed_ms();
        if (!verify(res, expected, "scaling")) return 1;
        if (t == 1) ms_first = ms;
        double speedup = ms_first / ms;
        std::cout << t << "\t" << ms << "\t" << speedup << "\n";
    }
    return 0;
}
