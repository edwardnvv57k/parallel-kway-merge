#include "algorithms/parallel_kway_sort.hpp"
#include "utils/data_gen.hpp"
#include "utils/verifier.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    size_t size = 1000000;
    int runs = 16, threads = 16;
    if (argc > 1) size = std::stoul(argv[1]);
    if (argc > 2) runs = std::stoi(argv[2]);
    if (argc > 3) threads = std::stoi(argv[3]);

    auto data = generate_random_array(size);
    auto expected = std_sort(data);
    auto result = parallel_kway_merge_sort(data, runs, threads);
    if (verify(result, expected))
        std::cout << "Correct\n";
    else
        std::cout << "Incorrect\n";
    return 0;
}