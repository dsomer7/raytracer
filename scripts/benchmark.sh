#!/usr/bin/env bash
# Runs the benchmark (lesson 13) single-threaded and on all threads, and prints a row for
# BENCHMARKS.md together with the machine and compiler it ran on.
# Close other heavy programs first. PIN_CPU=n pins the single-threaded run to CPU n.
set -euo pipefail
cd "$(dirname "$0")/.."  # the project root, wherever the script is run from

raytracer=./build/raytracer
if [[ ! -x $raytracer ]]; then
    echo "Error: build the project first (cmake -B build && cmake --build build)" >&2
    exit 1
fi

# The "Fastest: ... s" line of a benchmark run, as a number.
fastest() {
    "$@" 2>&1 | tr '\r' '\n' | sed -n 's/^Fastest: \([0-9.]*\) s.*/\1/p'
}

pin=()
if command -v taskset > /dev/null; then
    pin=(taskset -c "${PIN_CPU:-2}")
fi

cpu=$(lscpu | sed -n 's/^Model name: *//p' | head -n 1)
compiler=$(sed -n 's/^CMAKE_CXX_COMPILER:[A-Z]*=//p' build/CMakeCache.txt)
commit=$(git rev-parse --short HEAD 2> /dev/null || echo "not a git checkout")

echo "Machine:  $cpu, $(nproc) hardware threads"
echo "Compiler: $("$compiler" --version | head -n 1)"
echo "Commit:   $commit"
echo "Running the benchmark: one thread, then all threads..."

single=$(fastest "${pin[@]}" "$raytracer" bench --threads 1)
all=$(fastest "$raytracer" bench)

echo
echo "| Date | Commit | 1 thread | All threads |"
echo "|---|---|---|---|"
echo "| $(date +%Y-%m-%d) | $commit | $single s | $all s |"
