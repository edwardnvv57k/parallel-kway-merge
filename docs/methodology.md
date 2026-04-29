# Benchmarking Methodology

- Hardware: 16‑core, 16GB RAM, Ubuntu.
- Compiler: g++ 13 with `-O3 -march=native`.
- Each test includes a warm‑up run.
- Reported time is the best of 3 runs.
- Verification: full vector comparison against `std::sort`.
- Throughput = GB of input / time in seconds.