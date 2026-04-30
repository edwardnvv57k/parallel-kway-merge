#include "../src/algorithms/parallel_kway_sort.hpp"
#include "../src/algorithms/std_sort.hpp"
#include "../src/utils/data_gen.hpp"
#include "../src/utils/verifier.hpp"
#include <iostream>

int main() {
    for (size_t size : {1000, 10000, 100000}) {
        auto data = generate_random_array(size, 123);
        auto expected = data;
        std_sort(expected);
        for (int runs : {1,2,4,8}) {
            for (int threads : {1,2,4}) {
                auto res = parallel_kway_merge_sort(data, runs, threads);
                if (!verify(res, expected, "correctness")) return 1;
            }
        }
    }
    std::cout << "All correctness tests passed.\n";
    return 0;
}
