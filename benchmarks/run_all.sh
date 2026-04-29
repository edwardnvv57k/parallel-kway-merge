#!/bin/bash
mkdir -p ../results/raw
for cfg in configs/*.json; do
    name=$(basename "$cfg" .json)
    echo "Running $name ..."
    ../bin/benchmark --config "$cfg" > "../results/raw/${name}.txt" 2>&1
done