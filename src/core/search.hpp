#pragma once

#include "core/draw.hpp"
#include "core/move.hpp"
#include "core/position.hpp"

#include <cstdint>
#include <optional>

namespace knightfall {

inline constexpr int SEARCH_MATE_SCORE = 30'000;
inline constexpr int SEARCH_INFINITY = 32'000;

struct SearchResult {
    std::optional<Move> bestMove;
    int score = 0;
    std::uint64_t nodesSearched = 0;

    // Transposition-table instrumentation for search diagnostics/tests.
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;

    bool validHistory = false;
    bool drawClaimAvailable = false;
};

SearchResult searchBestMove(
    Position& position,
    RepetitionHistory& history,
    int depth
);

} // namespace knightfall
