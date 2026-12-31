# Knightfall

Knightfall is a chess engine developed from scratch in **C++20**. The project focuses on implementing core chess-engine architecture, search algorithms, evaluation, testing infrastructure, and reproducible performance measurement.

The objective is to build a technically sound chess engine while demonstrating practical C++ development, algorithm design, debugging, testing, and performance analysis.

## Features

### Chess Core
- Bitboard-based board representation.
- Legal move generation.
- Make/unmake move functionality.
- FEN parsing and serialization.
- Zobrist hashing.
- Draw detection and repetition history.
- Static Exchange Evaluation (SEE).
- Perft-based move-generation validation.

### Search
- Iterative deepening.
- Negamax search with alpha-beta pruning.
- Principal Variation Search (PVS).
- Transposition table.
- Move ordering and killer/history heuristics.
- Late Move Reductions (LMR).
- Quiescence search.

### Evaluation
- Classical chess evaluation.
- Configurable evaluation parameters.
- Dataset-based evaluation analysis.
- Texel-style evaluation tuning infrastructure.

### UCI Support
Knightfall implements the following UCI commands:

- `uci`
- `isready`
- `ucinewgame`
- `position startpos`
- `position fen`
- Position move sequences
- `go depth N`
- `stop`
- `quit`

Search runs asynchronously and supports cooperative cancellation. When interrupted, Knightfall returns the result from the last fully completed iterative-deepening iteration.

## Requirements

- C++20-compatible compiler
- CMake
- Make or another supported build system
- Threads library
- Zstandard (ZSTD)

The project has been developed and tested in an Ubuntu environment.

## Build

Clone the repository and enter the project directory:

```bash
git clone <repository-url>
cd Knightfall
```

Configure a Release build:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
```

Build the project:

```bash
cmake --build build-release -j
```

## Running Knightfall

Launch the engine:

```bash
./build-release/knightfall
```

Knightfall communicates through the Universal Chess Interface (UCI) protocol and can be tested using a compatible chess GUI or UCI client.

Example UCI interaction:

```text
uci
isready
position startpos
go depth 5
```

## Testing

Knightfall uses CTest for automated regression testing.

Run the complete test suite:

```bash
ctest --test-dir build-release --output-on-failure
```

The test suite covers:

- Bitboard and board representation
- Attack generation
- Position and move handling
- Move generation and legality
- Make/unmake integrity
- FEN parsing
- Perft
- Zobrist hashing
- Draw and repetition handling
- Evaluation
- Search
- Transposition table
- Static Exchange Evaluation
- Dataset and evaluation-tuning infrastructure

**Current regression status:** 26/26 tests passed.

## Search Benchmarking

Knightfall includes a dedicated search benchmark executable to measure performance and verify repeatability.

Build the benchmark:

```bash
cmake --build build-release --target benchmark_search -j
```

Run it:

```bash
./build-release/benchmark_search
```

An optional CSV output path can be supplied:

```bash
./build-release/benchmark_search benchmark_results.csv
```

### Benchmark methodology

The benchmark evaluates six chess positions:

1. Starting Position
2. Capture Position
3. Promotion Position
4. Poisoned Capture
5. X-ray Exchange
6. Quiet Tactical Position

Configuration:

| Parameter | Setting |
|---|---|
| Search depths | 2–7 |
| Warm-up runs | 1 |
| Measured runs | 5 |
| Reported time | Median |
| Transposition table | Enabled |
| LMR | Enabled |
| Build configuration | Release |

The benchmark records:

- Search score
- Best move
- Nodes searched
- Median execution time
- Nodes per second (NPS)
- Transposition-table probes, hits, and cutoffs
- Repeatability checks
- Expected-move checks where applicable

Results are exported to CSV, with one record for each position and search depth.

The benchmark also records compiler identification, compiler version, build type, and the number of hardware threads reported by the environment.

### Benchmark environment

The current baseline was measured using:

| Component | Configuration |
|---|---|
| CPU | Intel Core i3-1005G1 @ 1.20 GHz |
| Operating system | Ubuntu 22.04.5 LTS |
| Compiler | GNU 11.4.0 |
| Build type | Release |
| Hardware threads visible | 2 |
| Transposition table | Enabled |
| LMR | Enabled |

### Baseline benchmark results

The following table summarizes the depth-7 results from the current benchmark run.

| Position | Nodes | Median time (ms) | NPS |
|---|---:|---:|---:|
| Starting Position | 61,079 | 395.635 | 154,382 |
| Capture Position | 12,372 | 32.234 | 383,820 |
| Promotion Position | 22,486 | 42.053 | 534,700 |
| Poisoned Capture | 75,255 | 193.167 | 389,585 |
| X-ray Exchange | 147,636 | 553.839 | 266,568 |
| Quiet Tactical Position | 60,961 | 103.168 | 590,888 |

**Benchmark outcome:** PASS.

All 36 position-depth configurations passed repeatability checks. All applicable expected-move checks passed.

These measurements establish a reproducible search-performance reference for future optimization work. NPS and node counts are position-dependent, and the results should not be interpreted as a playing-strength or Elo rating.

### Reproducibility guidelines

For meaningful comparisons between engine versions:

- Use the same machine and operating environment.
- Use the same compiler and Release build configuration.
- Keep search settings and benchmark positions unchanged.
- Avoid running CPU-intensive background applications.
- Preserve the generated CSV output.
- Record CPU model and operating-system information alongside the results.

## Project Roadmap

The development roadmap is organized around establishing a reliable baseline before introducing more advanced engine features.

### Version 1.0 — Stable Baseline
- Stabilize core engine functionality.
- Complete UCI support.
- Validate search and transposition-table correctness.
- Maintain regression and perft tests.
- Establish reproducible performance benchmarks.
- Freeze the initial search and evaluation configuration.

### Evaluation Tuning
- Build and validate the evaluation dataset.
- Apply Texel-style parameter tuning.
- Compare tuned parameters against the baseline.
- Retain changes only when validation supports them.

### Version 1.1 — Improved Evaluation
- Integrate validated evaluation parameters.
- Measure the impact against the frozen baseline.

### Future Development — Version 2.0
- Introduce carefully selected search improvements.
- Explore more advanced evaluation techniques, including NNUE.
- Validate improvements through controlled testing and engine matches.

## Project Status

Knightfall has a functioning chess core, search implementation, evaluation infrastructure, UCI interface, automated regression suite, and reproducible search benchmark.

The current development focus is stabilizing and documenting the baseline before proceeding with playing-strength evaluation and subsequent improvements.

