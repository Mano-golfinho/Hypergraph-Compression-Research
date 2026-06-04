# Directed Hypergraph

This repository contains the code and resources for research on Directed Hypergraphs.

## Project Structure

- `src/`: Source code directory containing the core implementations.
  - `src/apps/`: Applications and algorithms (e.g., BFS, PageRank, SCC).
  - `src/preprocess/`: Data preprocessing scripts and tools.
  - `src/memory_measure/`: Tools for measuring memory usage.
- `include/`: Header files for the C++ implementation.
- `data/`: Datasets and input files.
- `scripts/`: Utility scripts.
- `result/`: Output and benchmarking results.

## Building the Project

The project uses a standard `Makefile` for building the source files. 

To build all subdirectories (`apps`, `preprocess`, `memory_measure`), run:
```bash
make all
```

To clean the compiled object files and executables:
```bash
make clean
```

To only clean the source directory object files:
```bash
make cleansrc
```

## Running Benchmarks

A benchmark script `run_benchmark.sh` is provided in the root directory to automate benchmarking. 
Make sure the executables are built before running the benchmarks.
