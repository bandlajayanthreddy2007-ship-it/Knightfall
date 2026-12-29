#pragma once

#include "core/draw.hpp"
#include "core/move.hpp"
#include "core/position.hpp"
#include "core/eval_params.hpp"

#include <cstdint>
#include <optional>

namespace knightfall {

inline constexpr int SEARCH_MATE_SCORE = 30'000;
inline constexpr int SEARCH_INFINITY = 32'000;

// Diagnostic LMR policies. CURRENT preserves the engine's existing policy.
enum class LMRPolicy {
    CURRENT,
    ONE_PLY,
    LATER_MOVES_ONLY,
    DISABLED
};

struct SearchResult {
    std::optional<Move> bestMove;
    int score = 0;
    std::uint64_t nodesSearched = 0;

    // Transposition-table instrumentation.
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;

    // LMR instrumentation, summed over all iterative-deepening iterations.
    // attempts: non-first moves examined at nodes with depth >= 3, LMR on.
    // reductions = onePly + twoPly = researches + failLows.
    std::uint64_t lmrAttempts = 0;
    std::uint64_t lmrOnePlyReductions = 0;
    std::uint64_t lmrTwoPlyReductions = 0;
    std::uint64_t lmrFailLows = 0;
    std::uint64_t lmrReductions = 0;
    std::uint64_t lmrResearches = 0;

    bool validHistory = false;
    bool drawClaimAvailable = false;
};

SearchResult searchBestMove(
    Position& position,
    RepetitionHistory& history,
    int depth,
    bool useTranspositionTable = true,
    bool useTTScoreCutoffs = true,
    bool useTTMoveOrdering = true,
    bool useLMR = true,
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT,
    const EvalParams& evalParams = EvalParams{}
);

} // namespace knightfall
