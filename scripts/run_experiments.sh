#!/usr/bin/env bash

set -e

BIN=../bin/benchmark
OUT=results.py

DEFAULT_THREADS=16
DEFAULT_SIZE=50000000
DEFAULT_CHUNK=100000
DEFAULT_RUNS=8

AVG_RUNS=2

run_and_avg() {
    local args="$1"

    local seq_sum=0
    local tbb_sum=0
    local kway_sum=0
    local worklist_sum=0

    for ((i=0;i<AVG_RUNS;i++)); do
        output=$($BIN $args)
        line=$(echo "$output" | grep "^RESULT")

        read _ seq tbb kway worklist <<< "$line"

        seq_sum=$(echo "$seq_sum + $seq" | bc -l)
        tbb_sum=$(echo "$tbb_sum + $tbb" | bc -l)
        kway_sum=$(echo "$kway_sum + $kway" | bc -l)
        worklist_sum=$(echo "$worklist_sum + $worklist" | bc -l)
    done

    echo "$(echo "$seq_sum/$AVG_RUNS" | bc -l),\
$(echo "$tbb_sum/$AVG_RUNS" | bc -l),\
$(echo "$kway_sum/$AVG_RUNS" | bc -l),\
$(echo "$worklist_sum/$AVG_RUNS" | bc -l)"
}

echo "# Auto-generated benchmark results" > $OUT

write_list() {
    local name=$1
    shift
    local arr=("$@")

    echo "$name = [" >> $OUT
    for v in "${arr[@]}"; do
        echo "    $v," >> $OUT
    done
    echo "]" >> $OUT
}

echo "Running experiment 1 (size)..."

SIZES=(1000000 5000000 10000000 20000000 50000000 100000000)

exp1_seq=()
exp1_tbb=()
exp1_kway=()
exp1_worklist=()

for s in "${SIZES[@]}"; do
    res=$(run_and_avg "--size $s --threads $DEFAULT_THREADS --runs $DEFAULT_RUNS --chunksize $DEFAULT_CHUNK")
    IFS=',' read -r seq tbb kway worklist <<< "$res"

    exp1_seq+=("$seq")
    exp1_tbb+=("$tbb")
    exp1_kway+=("$kway")
    exp1_worklist+=("$worklist")
done

write_list sizes "${SIZES[@]}"
write_list exp1_seq "${exp1_seq[@]}"
write_list exp1_tbb "${exp1_tbb[@]}"
write_list exp1_kway "${exp1_kway[@]}"
write_list exp1_worklist "${exp1_worklist[@]}"

echo "Running experiment 2 (threads)..."

THREADS=(2 4 8 16 24 32)

exp2_seq=()
exp2_tbb=()
exp2_kway=()
exp2_worklist=()

for t in "${THREADS[@]}"; do
    res=$(run_and_avg "--size $DEFAULT_SIZE --threads $t --runs $DEFAULT_RUNS --chunksize $DEFAULT_CHUNK")
    IFS=',' read -r seq tbb kway worklist <<< "$res"

    exp2_seq+=("$seq")
    exp2_tbb+=("$tbb")
    exp2_kway+=("$kway")
    exp2_worklist+=("$worklist")
done

write_list threads "${THREADS[@]}"
write_list exp2_seq "${exp2_seq[@]}"
write_list exp2_tbb "${exp2_tbb[@]}"
write_list exp2_kway "${exp2_kway[@]}"
write_list exp2_worklist "${exp2_worklist[@]}"

echo "Running experiment 3 (chunk size)..."

CHUNKS=(1000 10000 100000 500000 1000000)

exp3_seq=()
exp3_tbb=()
exp3_kway=()
exp3_worklist=()

for c in "${CHUNKS[@]}"; do
    res=$(run_and_avg "--size $DEFAULT_SIZE --threads $DEFAULT_THREADS --runs $DEFAULT_RUNS --chunksize $c")
    IFS=',' read -r seq tbb kway worklist <<< "$res"

    exp3_seq+=("$seq")
    exp3_tbb+=("$tbb")
    exp3_kway+=("$kway")
    exp3_worklist+=("$worklist")
done

write_list chunks "${CHUNKS[@]}"
write_list exp3_seq "${exp3_seq[@]}"
write_list exp3_tbb "${exp3_tbb[@]}"
write_list exp3_kway "${exp3_kway[@]}"
write_list exp3_worklist "${exp3_worklist[@]}"

echo "Running experiment 4 (runs)..."

RUNS_LIST=(2 4 8 16)

exp4_seq=()
exp4_tbb=()
exp4_kway=()
exp4_worklist=()

for r in "${RUNS_LIST[@]}"; do
    res=$(run_and_avg "--size $DEFAULT_SIZE --threads $DEFAULT_THREADS --runs $r --chunksize $DEFAULT_CHUNK")
    IFS=',' read -r seq tbb kway worklist <<< "$res"

    exp4_seq+=("$seq")
    exp4_tbb+=("$tbb")
    exp4_kway+=("$kway")
    exp4_worklist+=("$worklist")
done

write_list runs_list "${RUNS_LIST[@]}"
write_list exp4_seq "${exp4_seq[@]}"
write_list exp4_tbb "${exp4_tbb[@]}"
write_list exp4_kway "${exp4_kway[@]}"
write_list exp4_worklist "${exp4_worklist[@]}"

echo "Done. Results saved to $OUT"