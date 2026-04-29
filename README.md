# Parallel K-Way Merge Sort

High-performance parallel sorting using K-way merging with splitter-based load balancing.


## Directory Structure

```
parallel-kway-merge/
├── README.md
├── Makefile
├── requirements.txt
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── winner_tree.{hpp,cpp}
│   │   ├── splitter.{hpp,cpp}
│   │   └── kway_merge.{hpp,cpp}
│   ├── algorithms/
│   │   ├── parallel_kway_sort.{hpp,cpp}
│   │   ├── std_sort.hpp
│   │   └── tbb_sort.hpp
│   └── utils/
│       ├── timer.hpp
│       ├── data_gen.hpp
│       └── verifier.hpp
├── benchmarks/
│   ├── benchmark.cpp
│   ├── configs/{small,medium,large}.json
│   └── run_all.sh
├── tests/
│   ├── test_correctness.cpp
│   ├── test_edge_cases.cpp
│   └── test_scaling.cpp
├── scripts/
│   ├── plot.py
│   └── parse_results.py
└── docs/
    ├── design.md
    └── methodology.md
```


## Build

### Prerequisites

Ubuntu / Debian:

```
sudo apt-get install build-essential libtbb-dev python3 python3-pip
```

macOS:

```
brew install gcc tbb python3
pip3 install matplotlib numpy
```

### Compilation

```
cd parallel-kway-merge
make
```

Optional targets:

```
make bin/benchmark
make check
make clean
```


## Run

Default benchmark:

```
make run
```

Custom runs:

```
./bin/benchmark --size 50000000 --runs 16 --threads 16
./bin/benchmark --size 100000000 --runs 16 --threads 16
./bin/benchmark --size 200000000 --runs 16 --threads 16
```

Tests and scaling:

```
make check
./bin/test_scaling
./bin/test_scaling | python3 scripts/plot.py
```


## Benchmark Configurations

Small:

```
./bin/benchmark --size 10000000 --runs 8 --threads 8
./bin/benchmark --size 20000000 --runs 8 --threads 8
```

Medium:

```
./bin/benchmark --size 50000000 --runs 16 --threads 16
./bin/benchmark --size 100000000 --runs 16 --threads 16
```

Large:

```
./bin/benchmark --size 200000000 --runs 16 --threads 16
```


## Output Format

```
Size: 100000000 (381 MB)
Reference computed.
std::sort: 5234.56 ms
K-way (runs=16, thr=16): 1234.56 ms
Speedup vs std::sort: 4.24x
tbb::parallel_sort: 1456.78 ms
Speedup vs TBB: 1.18x
```


## Algorithm

The algorithm proceeds in six stages. The input is first divided into K runs, each of which is sorted independently using `std::sort`. A small sample is taken from each run to estimate splitters; these define value ranges for parallel partitioning. Each thread then identifies its assigned slices across all runs via binary search. These slices are merged locally using a winner tree, and the final result is obtained by concatenating per-thread outputs.


## Complexity

Sequential sorting requires (O(N \log N)) comparisons, while K-way merging reduces this to (O(N \log K)). The parallel span is: O(N/p) log K + K log (N)

In practice, the merge phase accounts for roughly half of the total runtime.


## Testing

Correctness is verified on random inputs of varying sizes and configurations. Edge cases include empty inputs, single elements, sorted and reverse-sorted arrays, and uniform values. Scaling tests measure performance from one to sixteen threads on a fixed dataset.


## Troubleshooting

If TBB is unavailable, the code still runs but skips the baseline comparison. Memory issues can be mitigated by reducing input size. GCC may emit spurious `memmove` warnings, which can be suppressed with `-Wno-stringop-overflow`. Ensure binaries have execute permissions if needed.


## Notes

Best performance is typically achieved when the number of runs matches the number of threads. Larger inputs improve parallel efficiency, though memory bandwidth becomes a limiting factor at scale. Load imbalance from sampling is usually within a small constant factor, and merge time dominates for larger K.


## Documentation

Further details are available in `docs/design.md` and `docs/methodology.md`.