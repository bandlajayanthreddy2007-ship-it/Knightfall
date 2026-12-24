
#include "core/search.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"
#include <cstdint>
#include <stdexcept>

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace knightfall;

struct BenchmarkPosition {
    std::string name;
    std::string fen;
};

struct BenchmarkRun {
    int score = 0;
    std::string bestMove = "None";
    std::uint64_t nodes = 0;
    double elapsedMs = 0.0;
};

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
            "Search rejected valid benchmark history."
        );
    }

    return run;
}

void runBenchmark(const BenchmarkPosition& test) {
    std::cout << "\n============================================\n";
    std::cout << "Position: " << test.name << '\n';
    std::cout << "============================================\n";

    for (int depth = 2; depth <= 6; ++depth) {

        // Warm-up runs are excluded from measurements.
        for (int i = 0; i < WARMUP_RUNS; ++i) {
            executeSearch(test, depth);
        }

        std::vector<BenchmarkRun> runs;

        for (int i = 0; i < MEASURED_RUNS; ++i) {
            runs.push_back(executeSearch(test, depth));
        }

        // Check that repeated searches return consistent results.
        const BenchmarkRun& reference = runs.front();

        bool consistent = true;

        for (const BenchmarkRun& run : runs) {
            if (run.score != reference.score ||
                run.bestMove != reference.bestMove ||
                run.nodes != reference.nodes) {
                consistent = false;
                break;
            }
        }

        std::vector<double> times;

        for (const BenchmarkRun& run : runs) {
            times.push_back(run.elapsedMs);
        }

        std::sort(times.begin(), times.end());

        const double medianMs =
            times[times.size() / 2];

        const double nps = medianMs > 0.0
            ? static_cast<double>(reference.nodes)
                / (medianMs / 1000.0)
            : 0.0;

        std::cout << "\nDepth:             " << depth << '\n';
        std::cout << "Best move:         " << reference.bestMove << '\n';
        std::cout << "Score:             " << reference.score << '\n';
        std::cout << "Nodes/search:      " << reference.nodes << '\n';

        std::cout << "Median time:       "
                  << std::fixed << std::setprecision(3)
                  << medianMs << " ms\n";

        std::cout << "Median NPS:        "
                  << std::fixed << std::setprecision(0)
                  << nps << '\n';

        std::cout << "Runs consistent:   "
                  << (consistent ? "YES" : "NO") << '\n';
    }
}

int main() {
    const std::vector<BenchmarkPosition> positions = {
        {
            "Starting Position",
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
        },
        {
            "Capture Position",
            "4k3/8/8/3q4/4P3/8/8/4K2R w - - 0 1"
        },
        {
            "Promotion Position",
            "4k3/P7/8/8/8/8/8/4K3 w - - 0 1"
        }
    };

    std::cout
        << "\n========== KNIGHTFALL SEARCH BENCHMARK ==========\n"
        << "Warm-up runs: " << WARMUP_RUNS << '\n'
        << "Measured runs: " << MEASURED_RUNS << '\n';

    try {
        for (const BenchmarkPosition& position : positions) {
            runBenchmark(position);
        }
    } catch (const std::exception& error) {
        std::cerr << "\nBenchmark failed: "
                  << error.what() << '\n';
        return 1;
    }

    std::cout << "\nBenchmark completed.\n";

    return 0;
}

