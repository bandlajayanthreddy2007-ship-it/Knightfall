#pragma once

#include "core/draw.hpp"
#include "core/move.hpp"
#include "core/position.hpp"
#include "core/eval_params.hpp"
#include "core/transposition_table.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace knightfall {

inline constexpr int SEARCH_MATE_SCORE = 30'000;
inline constexpr int SEARCH_INFINITY = 32'000;

// Optional wall-clock limits for UCI searches. Existing fixed-depth callers
// retain their previous behaviour when both deadlines are unset.
struct SearchLimits {
    std::optional<std::chrono::steady_clock::time_point> softDeadline;
    std::optional<std::chrono::steady_clock::time_point> hardDeadline;
};

// Diagnostic LMR policies. CURRENT preserves the engine's existing policy.
enum class LMRPolicy {
    CURRENT,
    ONE_PLY,
    LATER_MOVES_ONLY,
    DISABLED
};

struct LMRFailLowTrace {
    Move rootMove{};
    Move move{};
    int rootDepth = 0;
    int ply = 0;
    int nodeDepth = 0;
    std::size_t moveIndex = 0;
    int reduction = 0;
    int alpha = 0;
    int reducedScore = 0;
    int fullDepthScore = 0;
};

struct SearchResult {
    std::optional<Move> bestMove;
    int score = 0;
    int completedDepth = 0;
    std::uint64_t nodesSearched = 0;

    // Transposition-table instrumentation.
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;

    // LMR instrumentation, summed over all iterative-deepening iterations.
    std::uint64_t lmrAttempts = 0;
    std::uint64_t lmrOnePlyReductions = 0;
    std::uint64_t lmrTwoPlyReductions = 0;
    std::uint64_t lmrFailLows = 0;
    std::uint64_t lmrReductions = 0;
    std::uint64_t lmrResearches = 0;
    std::uint64_t lmrVerificationScoreChanges = 0;
    std::uint64_t lmrPvsResearches = 0;
    std::uint64_t lmrPvsScoreChanges = 0;
    std::uint64_t lmrFailLowVerifications = 0;
    std::uint64_t lmrFalseFailLows = 0;
    std::uint64_t lmrFailLowVerificationNodes = 0;
    std::vector<LMRFailLowTrace> lmrFalseFailLowTraces;

    bool validHistory = false;
    bool drawClaimAvailable = false;
};

// Diagnostic helper: search the subtree after a fixed root move.
SearchResult searchFixedRootMove(
    Position& position,
    RepetitionHistory& history,
    int depth,
    bool useLMR = true,
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT,
    bool useHistoryHeuristic = false,
    bool useHistoryMoveOrdering = false,
    bool useHistoryUpdates = false
);

SearchResult searchBestMove(
    Position& position,
    RepetitionHistory& history,
    int depth,
    bool useTranspositionTable = true,
    bool useTTScoreCutoffs = true,
    bool useTTMoveOrdering = true,
    bool useLMR = true,
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT,
    const EvalParams& evalParams = EvalParams{},
    bool useHistoryHeuristic = true,
    bool useHistoryMoveOrdering = true,
    bool useHistoryUpdates = true,
    bool verifyLMRFailLows = false,
    int lmrDisabledPly = -1,
    int lmrPly1MinMoveIndex = -1,
    int lmrEnabledOnlyPly = -1,
    TranspositionTable* sharedTranspositionTable = nullptr,
    std::atomic_bool* stopFlag = nullptr,
    const SearchLimits& limits = SearchLimits{}
);

} // namespace knightfall
