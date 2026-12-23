
#include "core/search.hpp"

#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"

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

void runBenchmark(const BenchmarkPosition& test) {
    std::cout << "\n============================================\n";
    std::cout << "Position: " << test.name << '\n';
    std::cout << "============================================\n";

    for (int depth = 2; depth <= 4; ++depth) {
        Position position;

        if (!parseFEN(test.fen, position)) {
            std::cerr << "Failed to parse FEN: "
                      << test.name << '\n';
            continue;
        }

        RepetitionHistory history;
        history.push(position.zobristHash);

        const auto start = std::chrono::steady_clock::now();

        const SearchResult result =
            searchBestMove(position, history, depth);

        const auto end = std::chrono::steady_clock::now();

        const double elapsed =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        const double nps = elapsed > 0.0
            ? static_cast<double>(result.nodesSearched)
                / (elapsed / 1000.0)
            : 0.0;

        std::cout << "\nDepth:       " << depth << '\n';

        std::cout << "Best move:   ";

        if (result.bestMove.has_value()) {
            std::cout << result.bestMove->toUci();
        } else {
            std::cout << "None";
        }

        std::cout << '\n';

        std::cout << "Score:       " << result.score << '\n';

        std::cout << "Nodes:       "
                  << result.nodesSearched << '\n';

        std::cout << "Time:        "
                  << std::fixed << std::setprecision(3)
                  << elapsed << " ms\n";

        std::cout << "NPS:         "
                  << std::fixed << std::setprecision(0)
                  << nps << '\n';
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

    std::cout << "\n========== KNIGHTFALL TACTICAL BENCHMARK ==========\n";

    for (const BenchmarkPosition& position : positions) {
        runBenchmark(position);
    }

    std::cout << "\nBenchmark completed.\n";

    return 0;
}

