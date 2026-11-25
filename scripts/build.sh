#!/bin/sh
# Run from any directory; keep the compiler flags identical for both modes.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
g++ -O2 -std=c++17 -Wall -Wextra -Wpedantic -fopenmp -Iinclude src/main.cpp src/kmeans.cpp -o build/kmeans
