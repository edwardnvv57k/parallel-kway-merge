# Design Document

## Algorithm
1. Split unsorted array into K runs.
2. Sort each run in parallel using `std::sort`.
3. Select splitters via reservoir sampling to balance merge load.
4. Each thread binary‑searches its value range in every run, then merges its slice with a winner tree.
5. Concatenate thread outputs.

## Data Structures
- Winner tree: segment tree for O(log K) per element merge.
- Splitter selection: O(K * log SAMPLE) with sampling.

## Complexity
- Sorting runs: O(N log (N/K)) work, parallel O((N/K) log (N/K)).
- Merging: O(N log K) work, parallel O((N/p) log K + K log N) span.