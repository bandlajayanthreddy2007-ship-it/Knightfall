
#include "core/search.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace knightfall;

struct BenchmarkPosition {
    std::string name;
    std::string fen;
    std::string expectedBestMove = "";
    int expectedFromDepth = 2;
};

struct BenchmarkRun {
    int score = 0;
    std::string bestMove = "None";
    std::uint64_t nodes = 0;
    double elapsedMs = 0.0;
};

constexpr int MIN_DEPTH = 2;
constexpr int MAX_DEPTH = 6;
constexpr int WARMUP_RUNS = 1;
constexpr int MEASURED_RUNS = 5;

BenchmarkRun executeSearch(
    const BenchmarkPosition& test,
    int depth
) {
    Position position;

    if (!parseFEN(test.fen, position)) {
        throw std::runtime_error(
            "Failed to parse FEN: " + test.name
        );
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const auto start = std::chrono::steady_clock::now();

    const SearchResult result =
        searchBestMove(position, history, depth);

    const auto end = std::chrono::steady_clock::now();

    BenchmarkRun run;

    run.score = result.score;
    run.nodes = result.nodesSearched;

    if (result.bestMove.has_value()) {
        run.bestMove = result.bestMove->toUci();
    }

    run.elapsedMs =
        std::chrono::duration<double, std::milli>(
            end - start
        ).count();

    if (!result.validHistory) {
        throw std::runtime_error(
            "Search rejected valid benchmark history: " +
            test.name
        );
    }

    return run;
}

bool resultsAreConsistent(
    const BenchmarkRun& reference,
    const BenchmarkRun& current
) {
    return
        reference.score == current.score &&
        reference.bestMove == current.bestMove &&
        reference.nodes == current.nodes;
}

bool runBenchmark(const BenchmarkPosition& test) {
    bool benchmarkPassed = true;

    std::cout << "\n========================================\n";
    std::cout << "Position: " << test.name << '\n';
    std::cout << "========================================\n";

    std::cout
        << std::left
        << std::setw(8) << "Depth"
        << std::setw(12) << "Score"
        << std::setw(14) << "Best Move"
        << std::setw(16) << "Nodes"
        << std::setw(16) << "Median (ms)"
        << std::setw(16) << "NPS"
        << std::setw(16) << "Consistency"
        << "Expected Move\n";

    for (int depth = MIN_DEPTH; depth <= MAX_DEPTH; ++depth) {

        // Warm-up runs
        for (int i = 0; i < WARMUP_RUNS; ++i) {
            executeSearch(test, depth);
        }

        std::vector<BenchmarkRun> runs;
        runs.reserve(MEASURED_RUNS);

        // Measured runs
        for (int i = 0; i < MEASURED_RUNS; ++i) {
            runs.push_back(executeSearch(test, depth));
        }

        const BenchmarkRun& reference = runs.front();

        // Check consistency across measured runs
        bool consistent = true;

        for (const auto& run : runs) {
            if (!resultsAreConsistent(reference, run)) {
                consistent = false;
                break;
            }
        }

        // Check expected best move only from the specified depth
        const bool shouldCheckExpectedMove =
            !test.expectedBestMove.empty() &&
            depth >= test.expectedFromDepth;

        const bool expectedMovePassed =
            !shouldCheckExpectedMove ||
            reference.bestMove == test.expectedBestMove;

        // Calculate median elapsed time
        std::vector<double> times;
        times.reserve(runs.size());

        for (const auto& run : runs) {
            times.push_back(run.elapsedMs);
        }

        std::sort(times.begin(), times.end());

        const double medianMs = times[times.size() / 2];

        const double nps =
            medianMs > 0.0
                ? static_cast<double>(reference.nodes) /
                      (medianMs / 1000.0)
                : 0.0;

        std::cout
            << std::left
            << std::setw(8) << depth
            << std::setw(12) << reference.score
            << std::setw(14) << reference.bestMove
            << std::setw(16) << reference.nodes
            << std::setw(16) << std::fixed
            << std::setprecision(2) << medianMs
            << std::setw(16) << std::fixed
            << std::setprecision(0) << nps
            << std::setw(16)
            << (consistent ? "PASS" : "FAIL")
            << (
                !shouldCheckExpectedMove
                    ? (
                        test.expectedBestMove.empty()
                            ? "NOT SET"
                            : "NOT REQUIRED"
                      )
                    : (expectedMovePassed ? "PASS" : "FAIL")
              )
            << '\n';

        if (!consistent) {
            std::cerr
                << "WARNING: Inconsistent search results at depth "
                << depth << " for "
                << test.name << '\n';

            benchmarkPassed = false;
        }

        if (shouldCheckExpectedMove && !expectedMovePassed) {
            std::cerr
                << "TACTICAL REGRESSION at depth "
                << depth << " for "
                << test.name
                << ": expected "
                << test.expectedBestMove
                << ", got "
                << reference.bestMove
                << '\n';

            benchmarkPassed = false;
        }
    }

    return benchmarkPassed;
}

int main() {
    const std::vector<BenchmarkPosition> positions = {

        {
            "Starting Position",
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/"
            "RNBQKBNR w KQkq - 0 1"
        },

        {
            "Capture Position",
            "4k3/8/8/3q4/4P3/8/8/4K2R w - - 0 1",
            "e4d5",
            3
        },

        {
            "Promotion Position",
            "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
            "a7a8q",
            2
        },

        {
            "Poisoned Capture",
            "3rk3/8/8/3p4/8/8/8/3QK3 w - - 0 1"
        },

        {
            "X-ray Exchange",
            "3rk3/8/8/R2b4/8/8/8/3QK3 w - - 0 1",
            "a5d5",
            2
        },

        {
            "Quiet Tactical Position",
            "7k/8/5KQ1/8/8/8/8/8 w - - 0 1",
            "g6g7",
            2
        }
    };

    std::cout << "========================================\n";
    std::cout << "          KNIGHTFALL BENCHMARK           \n";
    std::cout << "========================================\n";

    std::cout << "Warm-up runs: " << WARMUP_RUNS << '\n';
    std::cout << "Measured runs: " << MEASURED_RUNS << '\n';
    std::cout << "Depth range: "
              << MIN_DEPTH << " - " << MAX_DEPTH << '\n';

    bool allBenchmarksPassed = true;

    try {
        for (const auto& position : positions) {
            if (!runBenchmark(position)) {
                allBenchmarksPassed = false;
            }
        }
    }
    catch (const std::exception& exception) {
        std::cerr << "\nBenchmark failed: "
                  << exception.what() << '\n';

        return 1;
    }

    std::cout << "\n========================================\n";

    if (allBenchmarksPassed) {
        std::cout << "       BENCHMARK COMPLETED: PASS         \n";
    } else {
        std::cout << "       BENCHMARK COMPLETED: FAIL         \n";
    }

    std::cout << "========================================\n";

    return allBenchmarksPassed ? 0 : 1;
}
