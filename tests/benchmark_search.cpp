
#include "core/search.hpp"

#include "core/position.hpp"
#include "core/zobrist.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>

using namespace knightfall;

int main() {
    std::cout << "\n========== KNIGHTFALL SEARCH BENCHMARK ==========\n\n";

    for (int depth = 2; depth <= 4; ++depth) {
        Position position;
        position.setStartingPosition();

        RepetitionHistory history;
        history.push(position.zobristHash);

        const auto start = std::chrono::steady_clock::now();

        const SearchResult result =
            searchBestMove(position, history, depth);

        const auto end = std::chrono::steady_clock::now();

        const auto elapsed =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        const double nps = elapsed > 0.0
            ? static_cast<double>(result.nodesSearched)
                / (elapsed / 1000.0)
            : 0.0;

        std::cout << "Depth:       " << depth << '\n';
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

        std::cout << "----------------------------------------------\n";
    }

    std::cout << "\nBenchmark completed.\n";

    return 0;
}
