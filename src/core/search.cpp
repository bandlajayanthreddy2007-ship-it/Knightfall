#include "core/search.hpp"

#include "core/draw.hpp"
#include "core/evaluation.hpp"
#include "core/see.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"
#include "core/transposition_table.hpp"
#include "core/tt_reuse.hpp"
#include "core/tt_bounds.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <array>
#include <cstdint>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace knightfall {

namespace {

inline constexpr int MAX_SEARCH_PLY = 128;
inline constexpr int MAX_QUIESCENCE_PLY = 32;
inline constexpr int MAX_HISTORY_SCORE = 16'384;

// Late Move Reductions (LMR) tuning.
inline constexpr int LMR_MIN_DEPTH = 3;
inline constexpr std::size_t LMR_MIN_MOVE_INDEX = 3;

struct SearchContext {

    std::uint64_t nodes = 0;
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;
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
    bool verifyLMRFailLows = false;
    int lmrDisabledPly = -1;
    int lmrPly1MinMoveIndex = -1;
    int lmrEnabledOnlyPly = -1;
    int rootDepth = 0;
    std::optional<Move> rootMove = std::nullopt;
    std::vector<LMRFailLowTrace> lmrFalseFailLowTraces;

    // Evaluation parameters are owned by the search context so every
    // static evaluation in this search uses one consistent parameter set.
    EvalParams evalParams{};

    TranspositionTable localTranspositionTable{16};
    TranspositionTable* transpositionTable = nullptr;
    std::atomic_bool* stopFlag = nullptr;
    SearchLimits limits{};
    bool stopped = false;
    bool useTranspositionTable = true;
    bool useTTScoreCutoffs = true;
    bool useTTMoveOrdering = true;
    bool useLMR = true;
    bool useHistoryHeuristic = true;
    bool useHistoryMoveOrdering = true;
    bool useHistoryUpdates = true;
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT;

    std::array<
        std::array<std::optional<Move>, 2>,
        MAX_SEARCH_PLY
    > killerMoves{};

    std::array<
        std::array<
            std::array<int, 64>,
            64
        >,
        2
    > historyScores{};
};

bool shouldStop(SearchContext& context) {
    if (context.stopFlag != nullptr &&
        context.stopFlag->load(std::memory_order_relaxed)) {
        context.stopped = true;
    }

    if (context.limits.hardDeadline.has_value() &&
        std::chrono::steady_clock::now() >=
            *context.limits.hardDeadline) {
        context.stopped = true;
    }

    return context.stopped;
}


int evaluateForSideToMove(
    const Position& position,
    const EvalParams& params
) {

    const int whiteRelativeScore = evaluatePosition(position, params);

    return position.sideToMove == Color::WHITE
        ? whiteRelativeScore
        : -whiteRelativeScore;
}


bool canClaimDraw(
    const Position& position,
    const RepetitionHistory& history
) {
    return isFiftyMoveRuleDraw(position) ||
           history.isThreefoldRepetition();
}


bool isAutomaticDraw(const Position& position) {

    return isSeventyFiveMoveRuleDraw(position) ||
           isInsufficientMaterial(position);
}


bool isIrreversibleForRepetition(
    const UndoInfo& undo,
    const Position& position
) {
    return typeOf(undo.movedPiece) == PieceType::PAWN ||
           isValidPiece(undo.capturedPiece) ||
           undo.previousCastlingRights != position.castlingRights;
}


// ============================================================
// Move Ordering
// ============================================================

int pieceOrderingValue(PieceType piece) {

    switch (piece) {
        case PieceType::PAWN:   return 100;
        case PieceType::KNIGHT: return 300;
        case PieceType::BISHOP: return 300;
        case PieceType::ROOK:   return 500;
        case PieceType::QUEEN:  return 900;
        case PieceType::KING:   return 10'000;
    }

    return 0;
}


Piece pieceAt(const Position& position, Square square) {

    const Bitboard mask =
        Bitboard{1} << squareIndex(square);

    for (int i = 0; i < 12; ++i) {

        if ((position.board.pieces[i] & mask) != 0) {
            return static_cast<Piece>(i + 1);
        }
    }

    return Piece::NONE;
}


// ============================================================
// Killer Heuristic
// ============================================================

void storeKillerMove(
    SearchContext& context,
    int ply,
    const Move& move
) {

    if (ply < 0 || ply >= MAX_SEARCH_PLY) {
        return;
    }

    auto& killers = context.killerMoves[ply];

    if (killers[0].has_value() && *killers[0] == move) {
        return;
    }

    if (killers[1].has_value() && *killers[1] == move) {
        return;
    }

    killers[1] = killers[0];
    killers[0] = move;
}


// ============================================================
// History Heuristic
// ============================================================

int getHistoryScore(
    const Position& position,
    const Move& move,
    const SearchContext& context
) {

    if (!context.useHistoryHeuristic ||
        !context.useHistoryMoveOrdering) {
        return 0;
    }

    const int side = static_cast<int>(position.sideToMove);
    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    return context.historyScores[side][from][to];
}


void updateHistoryScore(
    const Position& position,
    const Move& move,
    SearchContext& context,
    int depth
) {

    if (!context.useHistoryHeuristic ||
        !context.useHistoryUpdates) {
        return;
    }

    const int side = static_cast<int>(position.sideToMove);
    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    const int boundedDepth = std::min(depth, 20);
    const int bonus = boundedDepth * boundedDepth;

    int& currentScore =
        context.historyScores[side][from][to];

    currentScore += bonus -
        (currentScore * bonus / MAX_HISTORY_SCORE);
}


// ============================================================
// Combined Move Ordering
// ============================================================

struct MoveOrderingKey {
    int priority = 0;
    int primary = 0;
    int secondary = 0;

    bool operator>(const MoveOrderingKey& other) const {
        if (priority != other.priority) {
            return priority > other.priority;
        }
        if (primary != other.primary) {
            return primary > other.primary;
        }
        return secondary > other.secondary;
    }
};

MoveOrderingKey moveOrderingKey(
    const Position& position,
    const Move& move,
    const SearchContext& context,
    int ply,
    const std::optional<Move>& ttMove
) {
    // Explicit priority bands prevent one heuristic from accidentally
    // overpowering another category.
    if (ttMove.has_value() && *ttMove == move) {
        return {6, 0, 0};
    }

    if (move.isPromotion()) {
        // Promotion moves are always searched before ordinary captures.
        return {
            5,
            pieceOrderingValue(move.promotion),
            move.isCapture()
                ? staticExchangeEvaluation(position, move)
                : 0
        };
    }

    if (move.isCapture()) {
        Piece victim = Piece::NONE;

        if (move.flag == MoveFlag::EN_PASSANT) {
            victim = position.sideToMove == Color::WHITE
                ? Piece::B_PAWN
                : Piece::W_PAWN;
        } else {
            victim = pieceAt(position, move.to);
        }

        const Piece attacker = pieceAt(position, move.from);

        if (!isValidPiece(victim) || !isValidPiece(attacker)) {
            return {4, -SEARCH_INFINITY, 0};
        }

        const int seeScore =
            staticExchangeEvaluation(position, move);

        const int mvvLvaScore =
            10 * pieceOrderingValue(typeOf(victim))
            - pieceOrderingValue(typeOf(attacker));

        // SEE is the primary capture key; MVV-LVA only breaks ties.
        return {4, seeScore, mvvLvaScore};
    }

    if (ply >= 0 && ply < MAX_SEARCH_PLY) {
        const auto& killers = context.killerMoves[ply];

        if (killers[0].has_value() && *killers[0] == move) {
            return {3, 2, 0};
        }

        if (killers[1].has_value() && *killers[1] == move) {
            return {3, 1, 0};
        }
    }

    return {
        2,
        getHistoryScore(position, move, context),
        0
    };
}

void orderMoves(
    const Position& position,
    std::vector<Move>& moves,
    const SearchContext& context,
    int ply,
    const std::optional<Move>& ttMove = std::nullopt
) {
    struct ScoredMove {
        Move move;
        MoveOrderingKey key;
    };

    std::vector<ScoredMove> scoredMoves;
    scoredMoves.reserve(moves.size());

    // Compute each move's ordering key exactly once. In particular,
    // SEE is no longer recalculated by repeated sort comparisons.
    for (const Move& move : moves) {
        scoredMoves.push_back({
            move,
            moveOrderingKey(position, move, context, ply, ttMove)
        });
    }

    std::stable_sort(
        scoredMoves.begin(),
        scoredMoves.end(),
        [](const ScoredMove& a, const ScoredMove& b) {
            return a.key > b.key;
        }
    );

    for (std::size_t i = 0; i < moves.size(); ++i) {
        moves[i] = scoredMoves[i].move;
    }
}

// ============================================================
// Quiescence Search
// ============================================================

int quiescence(
    Position& position,
    RepetitionHistory& history,
    int alpha,
    int beta,
    int ply,
    int qPly,
    SearchContext& context
) {

    if (shouldStop(context)) {
        return 0;
    }

    ++context.nodes;

    std::vector<Move> legalMoves =
        generateLegalMoves(position);

    const bool inCheck =
        isKingInCheck(position, position.sideToMove);

    // Detect checkmate and stalemate before evaluation.
    if (legalMoves.empty()) {
        return inCheck
            ? -SEARCH_MATE_SCORE + ply
            : 0;
    }

    if (isAutomaticDraw(position)) {
        return 0;
    }

    const bool claimAvailable =
        canClaimDraw(position, history);

    int bestScore = claimAvailable
        ? 0
        : -SEARCH_INFINITY;

    // --------------------------------------------------------
    // Absolute search-ply safety limit
    // --------------------------------------------------------

    // This is the final guard for exceptionally long checking
    // sequences. Terminal positions and automatic draws have
    // already been handled above.
    if (ply >= MAX_SEARCH_PLY) {

        const int fallbackScore =
            evaluateForSideToMove(position, context.evalParams);

        return claimAvailable
            ? std::max(0, fallbackScore)
            : fallbackScore;
    }

    // --------------------------------------------------------
    // Quiescence safety limit
    // --------------------------------------------------------

    // At the normal qsearch limit, stop tactical expansion only
    // when the side to move is not in check. A checked position
    // must still search its legal evasions.
    if (qPly >= MAX_QUIESCENCE_PLY && !inCheck) {

        const int fallbackScore =
            evaluateForSideToMove(position, context.evalParams);

        return claimAvailable
            ? std::max(0, fallbackScore)
            : fallbackScore;
    }

    // --------------------------------------------------------
    // Stand-pat evaluation
    // --------------------------------------------------------

    if (!inCheck) {

        const int standPat =
            evaluateForSideToMove(position, context.evalParams);

        bestScore = std::max(bestScore, standPat);

        if (bestScore >= beta) {
            return bestScore;
        }

        alpha = std::max(alpha, bestScore);

    } else if (claimAvailable) {

        // A draw claim is an available alternative.
        // Stand-pat evaluation itself is forbidden in check.
        alpha = std::max(alpha, 0);

        if (alpha >= beta) {
            return 0;
        }
    }

    // --------------------------------------------------------
    // Select moves
    // --------------------------------------------------------

    if (!inCheck) {

        // Outside check, only captures and promotions are
        // searched in quiescence.
        legalMoves.erase(
            std::remove_if(
                legalMoves.begin(),
                legalMoves.end(),
                [](const Move& move) {
                    return !move.isCapture() &&
                           !move.isPromotion();
                }
            ),
            legalMoves.end()
        );
    }

    // In check, retain every legal evasion.
    orderMoves(position, legalMoves, context, ply);

    // --------------------------------------------------------
    // Recursive tactical search
    // --------------------------------------------------------

    for (const Move& move : legalMoves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        const bool irreversible =
            isIrreversibleForRepetition(undo, position);

        history.push(position.zobristHash, irreversible);

        const int score = -quiescence(
            position,
            history,
            -beta,
            -alpha,
            ply + 1,
            qPly + 1,
            context
        );

        if (shouldStop(context)) {
            history.pop();
            unmakeMove(position, move, undo);
            return 0;
        }

        history.pop();

        unmakeMove(position, move, undo);

        if (score > bestScore) {
            bestScore = score;
        }

        alpha = std::max(alpha, score);

        if (alpha >= beta) {
            break;
        }
    }

    return bestScore;
}


// ============================================================
// Negamax Search with Transposition Table
// ============================================================

int negamax(
    Position& position,
    RepetitionHistory& history,
    int depth,
    int alpha,
    int beta,
    int ply,
    SearchContext& context
) {

    if (shouldStop(context)) {
        return 0;
    }

    // The horizon is handled by quiescence, which counts
    // its own node. This avoids counting the same node twice.
    if (depth <= 0 || ply >= MAX_SEARCH_PLY) {
        // Route the absolute ply limit through quiescence so it
        // can still recognize checkmate, stalemate and automatic
        // draws before applying its final static-evaluation guard.
        return quiescence(
            position,
            history,
            alpha,
            beta,
            ply,
            0,
            context
        );
    }

    ++context.nodes;

    std::vector<Move> legalMoves =
        generateLegalMoves(position);

    const bool inCheck =
        isKingInCheck(position, position.sideToMove);

    // Checkmate and stalemate must be handled before TT probing.
    if (legalMoves.empty()) {
        return inCheck
            ? -SEARCH_MATE_SCORE + ply
            : 0;
    }

    if (isAutomaticDraw(position)) {
        return 0;
    }

    const bool claimAvailable =
        canClaimDraw(position, history);

    const int originalAlpha = alpha;

    // --------------------------------------------------------
    // TT Probe
    // --------------------------------------------------------

    std::optional<Move> ttMove = std::nullopt;

    if (context.useTranspositionTable) {

        ++context.ttProbes;

        const TTEntry* ttEntry =
            context.transpositionTable->probe(position.zobristHash);

        if (ttEntry != nullptr) {

            ++context.ttHits;

            if (context.useTTMoveOrdering) {
                ttMove = ttEntry->bestMove;
            }

            const bool scoreReusable =
                detail::canReuseTTScore(
                    history.isAtReversibleBoundary(),
                    claimAvailable,
                    ttEntry->halfmoveClock,
                    position.halfmoveClock,
                    ttEntry->depth,
                    depth
                );

            if (context.useTTScoreCutoffs && scoreReusable) {

                const int ttScore =
                    scoreFromTT(ttEntry->score, ply);

                if (detail::canCutoffWithTTBound(
                        ttEntry->bound,
                        ttScore,
                        alpha,
                        beta
                    )) {
                    ++context.ttScoreCutoffs;
                    return ttScore;
                }
            }
        }
    }

    // TT move is useful for ordering even when its score
    // cannot safely be reused.
    orderMoves(position, legalMoves, context, ply, ttMove);

    int bestScore = claimAvailable
        ? 0
        : -SEARCH_INFINITY;

    std::optional<Move> bestMove = std::nullopt;

    if (claimAvailable) {

        alpha = std::max(alpha, 0);

        if (alpha >= beta) {
            return 0;
        }
    }

    // --------------------------------------------------------
    // Alpha-Beta Move Search
    // --------------------------------------------------------

    bool firstMove = true;
    std::size_t moveIndex = 0;

    for (const Move& move : legalMoves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        // After the move, sideToMove is the opponent.
        // Never reduce a move that gives check.
        const bool givesCheck =
            isKingInCheck(position, position.sideToMove);

        const bool irreversible =
            isIrreversibleForRepetition(undo, position);

        history.push(position.zobristHash, irreversible);

        int score = 0;
        bool wasReduced = false;

        if (firstMove) {

            // The principal move always receives a full-depth,
            // full-window search. LMR is only for later moves.
            score = -negamax(
                position,
                history,
                depth - 1,
                -beta,
                -alpha,
                ply + 1,
                context
            );

            if (shouldStop(context)) {
                history.pop();
                unmakeMove(position, move, undo);
                return 0;
            }

        } else {

            // Do not reduce moves that have useful ordering signals:
            // captures, promotions, the TT move, or either killer.
            bool isKiller = false;

            if (ply >= 0 && ply < MAX_SEARCH_PLY) {
                const auto& killers = context.killerMoves[ply];

                isKiller =
                    (killers[0].has_value() && *killers[0] == move) ||
                    (killers[1].has_value() && *killers[1] == move);
            }

            std::size_t minimumMoveIndex =
                context.lmrPolicy == LMRPolicy::LATER_MOVES_ONLY
                    ? LMR_MIN_MOVE_INDEX + 2
                    : LMR_MIN_MOVE_INDEX;

            // Diagnostic control: tighten LMR eligibility only at ply 1.
            // A negative value preserves the policy's existing threshold.
            if (ply == 1 && context.lmrPly1MinMoveIndex >= 0) {
                minimumMoveIndex = static_cast<std::size_t>(
                    context.lmrPly1MinMoveIndex
                );
            }

            const bool lmrActive =
                context.useLMR &&
                context.lmrPolicy != LMRPolicy::DISABLED &&
                depth >= LMR_MIN_DEPTH &&
                (context.lmrDisabledPly < 0 ||
                 ply != context.lmrDisabledPly) &&
                (context.lmrEnabledOnlyPly < 0 ||
                 ply == context.lmrEnabledOnlyPly);

            if (lmrActive) {
                ++context.lmrAttempts;
            }

            const bool canReduce =
                lmrActive &&
                moveIndex >= minimumMoveIndex &&
                !inCheck &&
                !givesCheck &&
                !move.isCapture() &&
                !move.isPromotion() &&
                !isKiller &&
                !(ttMove.has_value() && *ttMove == move);

            if (canReduce) {
                wasReduced = true;

                // Reduce late, quiet moves by one ply. At greater
                // depth and later move indices, reduce by two plies.
                int reduction = 1;

                // CURRENT retains the original adaptive 1/2-ply policy.
                // ONE_PLY tests whether the deeper reduction is too aggressive.
                // LATER_MOVES_ONLY uses the original reduction size but delays
                // eligibility until more moves have been searched.
                if (context.lmrPolicy == LMRPolicy::CURRENT ||
                    context.lmrPolicy == LMRPolicy::LATER_MOVES_ONLY) {
                    if (depth >= 6 && moveIndex >= 6) {
                        reduction = 2;
                    }
                }

                ++context.lmrReductions;
                ++(reduction == 2 ? context.lmrTwoPlyReductions
                                  : context.lmrOnePlyReductions);

                const int reducedDepth =
                    std::max(0, depth - 1 - reduction);

                // First test the late move at reduced depth with
                // a null window.
                score = -negamax(
                    position,
                    history,
                    reducedDepth,
                    -alpha - 1,
                    -alpha,
                    ply + 1,
                    context
                );
                if (shouldStop(context)) {
                    history.pop();
                    unmakeMove(position, move, undo);
                    return 0;
                }
                const int reducedSearchScore = score;

                // If it beats alpha, verify it at the full depth
                // before accepting the result.
                if (score > alpha) {
                    ++context.lmrResearches;
                    score = -negamax(
                        position,
                        history,
                        depth - 1,
                        -alpha - 1,
                        -alpha,
                        ply + 1,
                        context
                    );
                    if (shouldStop(context)) {
                        history.pop();
                        unmakeMove(position, move, undo);
                        return 0;
                    }
                    if (score != reducedSearchScore) {
                        ++context.lmrVerificationScoreChanges;
                    }
                } else {
                    ++context.lmrFailLows;

                    // Diagnostic-only shadow verification: re-run this move
                    // at full depth in a copied context. Any killer/history/TT
                    // updates made by the shadow search remain isolated from
                    // the real search. The copied flag is disabled to prevent
                    // recursive shadow-verification explosions.
                    if (context.verifyLMRFailLows) {
                        SearchContext verificationContext = context;
                        verificationContext.localTranspositionTable =
                            *context.transpositionTable;
                        verificationContext.transpositionTable =
                            &verificationContext.localTranspositionTable;
                        verificationContext.verifyLMRFailLows = false;

                        const std::uint64_t nodesBefore =
                            verificationContext.nodes;

                        const int fullDepthScore = -negamax(
                            position,
                            history,
                            depth - 1,
                            -alpha - 1,
                            -alpha,
                            ply + 1,
                            verificationContext
                        );

                        if (shouldStop(verificationContext)) {
                            context.stopped = true;
                            history.pop();
                            unmakeMove(position, move, undo);
                            return 0;
                        }

                        ++context.lmrFailLowVerifications;
                        context.lmrFailLowVerificationNodes +=
                            verificationContext.nodes - nodesBefore;

                        // A reduced fail-low that fails high at full depth
                        // is a false fail-low: ordinary LMR would have skipped
                        // a move that deserved full-depth verification.
                        if (fullDepthScore > alpha) {
                            ++context.lmrFalseFailLows;

                            if (context.rootMove.has_value()) {
                                context.lmrFalseFailLowTraces.push_back({
                                    *context.rootMove,
                                    move,
                                    context.rootDepth,
                                    ply,
                                    depth,
                                    moveIndex,
                                    reduction,
                                    alpha,
                                    reducedSearchScore,
                                    fullDepthScore
                                });
                            }
                        }
                    }
                }

            } else {

                // Non-reduced later moves receive the usual
                // full-depth null-window PVS search.
                score = -negamax(
                    position,
                    history,
                    depth - 1,
                    -alpha - 1,
                    -alpha,
                    ply + 1,
                    context
                );
                if (shouldStop(context)) {
                    history.pop();
                    unmakeMove(position, move, undo);
                    return 0;
                }
            }

            // A move that beats alpha is verified with a full
            // window unless it already causes a beta cutoff.
            if (score > alpha && score < beta) {

                const int pvsWindowScore = score;
                if (wasReduced) {
                    ++context.lmrPvsResearches;
                }

                score = -negamax(
                    position,
                    history,
                    depth - 1,
                    -beta,
                    -alpha,
                    ply + 1,
                    context
                );

                if (shouldStop(context)) {
                    history.pop();
                    unmakeMove(position, move, undo);
                    return 0;
                }

                if (wasReduced && score != pvsWindowScore) {
                    ++context.lmrPvsScoreChanges;
                }
            }
        }

        firstMove = false;
        ++moveIndex;

        history.pop();

        unmakeMove(position, move, undo);

        if (score > bestScore) {

            bestScore = score;
            bestMove = move;
        }

        alpha = std::max(alpha, score);

        if (alpha >= beta) {

            if (!move.isCapture() && !move.isPromotion()) {

                storeKillerMove(context, ply, move);

                updateHistoryScore(
                    position,
                    move,
                    context,
                    depth
                );
            }

            break;
        }
    }

    // --------------------------------------------------------
    // TT Store
    // --------------------------------------------------------

    const bool repetitionSafe =
        history.isAtReversibleBoundary() &&
        !claimAvailable;

    if (context.useTranspositionTable && repetitionSafe) {

        BoundType bound = BoundType::EXACT;

        if (bestScore <= originalAlpha) {

            bound = BoundType::UPPERBOUND;

        } else if (bestScore >= beta) {

            bound = BoundType::LOWERBOUND;
        }

        context.transpositionTable->store(
            position.zobristHash,
            depth,
            bestScore,
            bound,
            bestMove,
            position.halfmoveClock,
            ply
        );
    }

    return bestScore;
}

} // namespace


// ============================================================
// Root Search with Iterative Deepening
// ============================================================

SearchResult searchBestMove(
    Position& position,
    RepetitionHistory& history,
    int depth,
    bool useTranspositionTable,
    bool useTTScoreCutoffs,
    bool useTTMoveOrdering,
    bool useLMR,
    LMRPolicy lmrPolicy,
    const EvalParams& evalParams,
    bool useHistoryHeuristic,
    bool useHistoryMoveOrdering,
    bool useHistoryUpdates,
    bool verifyLMRFailLows,
    int lmrDisabledPly,
    int lmrPly1MinMoveIndex,
    int lmrEnabledOnlyPly,
    TranspositionTable* sharedTranspositionTable,
    std::atomic_bool* stopFlag,
    const SearchLimits& limits
) {

    SearchResult result;

    if (depth < 1 ||
        !history.endsWith(position.zobristHash)) {
        return result;
    }

    result.validHistory = true;

    // One context is shared by every iteration. In particular,
    // the transposition table and move-ordering heuristics retain
    // information gathered by shallower iterations.
    SearchContext context;
    context.transpositionTable = sharedTranspositionTable != nullptr
        ? sharedTranspositionTable
        : &context.localTranspositionTable;
    context.stopFlag = stopFlag;
    context.limits = limits;
    context.useTranspositionTable = useTranspositionTable;
    context.useTTScoreCutoffs =
        useTranspositionTable && useTTScoreCutoffs;
    context.useTTMoveOrdering =
        useTranspositionTable && useTTMoveOrdering;
    context.useLMR = useLMR;
    context.useHistoryHeuristic = useHistoryHeuristic;
    context.useHistoryMoveOrdering = useHistoryMoveOrdering;
    context.useHistoryUpdates = useHistoryUpdates;
    context.lmrPolicy = lmrPolicy;
    context.evalParams = evalParams;
    context.verifyLMRFailLows = verifyLMRFailLows;
    context.lmrDisabledPly = lmrDisabledPly;
    context.lmrPly1MinMoveIndex = lmrPly1MinMoveIndex;
    context.lmrEnabledOnlyPly = lmrEnabledOnlyPly;

    std::vector<Move> legalMoves =
        generateLegalMoves(position);

    const bool inCheck =
        isKingInCheck(position, position.sideToMove);

    if (legalMoves.empty()) {

        result.score = inCheck
            ? -SEARCH_MATE_SCORE
            : 0;

        return result;
    }

    if (isAutomaticDraw(position)) {

        result.score = 0;
        return result;
    }

    result.drawClaimAvailable =
        canClaimDraw(position, history);

    const int beta = SEARCH_INFINITY;

    // Iterative deepening: complete depth 1, then depth 2, and so
    // on, up to the requested maximum depth.
    for (int currentDepth = 1;
         currentDepth <= depth;
         ++currentDepth) {

        if (shouldStop(context)) {
            break;
        }

        // Soft deadline: finish the current iteration, then avoid starting
        // another one. The hard deadline remains active inside the search.
        if (result.completedDepth > 0 &&
            context.limits.softDeadline.has_value() &&
            std::chrono::steady_clock::now() >=
                *context.limits.softDeadline) {
            break;
        }

        context.rootDepth = currentDepth;

        // The previous iteration's principal move is a strong
        // candidate, so search it first at the new depth.
        if (result.bestMove.has_value()) {

            const auto previousBest = std::find(
                legalMoves.begin(),
                legalMoves.end(),
                *result.bestMove
            );

            if (previousBest != legalMoves.end()) {
                std::rotate(
                    legalMoves.begin(),
                    previousBest,
                    previousBest + 1
                );
            }
        }

        int alpha = -SEARCH_INFINITY;

        int iterationBestScore = result.drawClaimAvailable
            ? 0
            : -SEARCH_INFINITY;

        std::optional<Move> iterationBestMove = std::nullopt;

        bool firstMove = true;
        bool iterationAborted = false;

        for (const Move& move : legalMoves) {

            if (shouldStop(context)) {
                iterationAborted = true;
                break;
            }

            context.rootMove = move;

            UndoInfo undo;

            makeMove(position, move, undo);

            const bool irreversible =
                isIrreversibleForRepetition(undo, position);

            history.push(position.zobristHash, irreversible);

            int score = 0;

            if (firstMove) {

                // Search the first root move with the full window.
                score = -negamax(
                    position,
                    history,
                    currentDepth - 1,
                    -beta,
                    -alpha,
                    1,
                    context
                );

                if (shouldStop(context)) {
                    history.pop();
                    unmakeMove(position, move, undo);
                    iterationAborted = true;
                    break;
                }

            } else {

                // Test later root moves with a null window first.
                score = -negamax(
                    position,
                    history,
                    currentDepth - 1,
                    -alpha - 1,
                    -alpha,
                    1,
                    context
                );

                if (shouldStop(context)) {
                    history.pop();
                    unmakeMove(position, move, undo);
                    iterationAborted = true;
                    break;
                }

                // Re-search any move that improves alpha using
                // the full window to obtain its accurate score.
                if (score > alpha && score < beta) {

                    score = -negamax(
                        position,
                        history,
                        currentDepth - 1,
                        -beta,
                        -alpha,
                        1,
                        context
                    );

                    if (shouldStop(context)) {
                        history.pop();
                        unmakeMove(position, move, undo);
                        iterationAborted = true;
                        break;
                    }
                }
            }

            firstMove = false;

            history.pop();

            unmakeMove(position, move, undo);

            if (score > iterationBestScore) {

                iterationBestScore = score;
                iterationBestMove = move;
            }

            alpha = std::max(alpha, score);
        }

        // Never publish a partially searched iteration after stop.
        if (iterationAborted) {
            break;
        }

        result.score = iterationBestScore;
        result.bestMove = iterationBestMove;
        result.completedDepth = currentDepth;
    }

    result.nodesSearched = context.nodes;
    result.ttProbes = context.ttProbes;
    result.ttHits = context.ttHits;
    result.ttScoreCutoffs = context.ttScoreCutoffs;
    result.lmrAttempts = context.lmrAttempts;
    result.lmrOnePlyReductions = context.lmrOnePlyReductions;
    result.lmrTwoPlyReductions = context.lmrTwoPlyReductions;
    result.lmrFailLows = context.lmrFailLows;
    result.lmrReductions = context.lmrReductions;
    result.lmrResearches = context.lmrResearches;
    result.lmrVerificationScoreChanges = context.lmrVerificationScoreChanges;
    result.lmrPvsResearches = context.lmrPvsResearches;
    result.lmrPvsScoreChanges = context.lmrPvsScoreChanges;
    result.lmrFailLowVerifications = context.lmrFailLowVerifications;
    result.lmrFalseFailLows = context.lmrFalseFailLows;
    result.lmrFailLowVerificationNodes =
        context.lmrFailLowVerificationNodes;
    result.lmrFalseFailLowTraces =
        std::move(context.lmrFalseFailLowTraces);

    return result;
}


// ============================================================
// Diagnostic fixed-root-move search
// ============================================================

SearchResult searchFixedRootMove(
    Position& position,
    RepetitionHistory& history,
    int depth,
    bool useLMR,
    LMRPolicy lmrPolicy,
    bool useHistoryHeuristic,
    bool useHistoryMoveOrdering,
    bool useHistoryUpdates
) {
    SearchResult result;

    if (depth < 1 || !history.endsWith(position.zobristHash)) {
        return result;
    }

    result.validHistory = true;

    SearchContext context;
    context.transpositionTable = &context.localTranspositionTable;
    context.useTranspositionTable = false;
    context.useTTScoreCutoffs = false;
    context.useTTMoveOrdering = false;
    context.useLMR = useLMR;
    context.useHistoryHeuristic = useHistoryHeuristic;
    context.useHistoryMoveOrdering = useHistoryMoveOrdering;
    context.useHistoryUpdates = useHistoryUpdates;
    context.lmrPolicy = lmrPolicy;

    int score = 0;
    for (int currentDepth = 1; currentDepth <= depth; ++currentDepth) {
        context.rootDepth = currentDepth;
        score = negamax(
            position,
            history,
            currentDepth - 1,
            -SEARCH_INFINITY,
            SEARCH_INFINITY,
            1,
            context
        );
    }

    result.score = score;
    result.nodesSearched = context.nodes;
    result.ttProbes = context.ttProbes;
    result.ttHits = context.ttHits;
    result.ttScoreCutoffs = context.ttScoreCutoffs;
    result.lmrAttempts = context.lmrAttempts;
    result.lmrOnePlyReductions = context.lmrOnePlyReductions;
    result.lmrTwoPlyReductions = context.lmrTwoPlyReductions;
    result.lmrFailLows = context.lmrFailLows;
    result.lmrReductions = context.lmrReductions;
    result.lmrResearches = context.lmrResearches;
    result.lmrVerificationScoreChanges = context.lmrVerificationScoreChanges;
    result.lmrPvsResearches = context.lmrPvsResearches;
    result.lmrPvsScoreChanges = context.lmrPvsScoreChanges;
    result.lmrFailLowVerifications = context.lmrFailLowVerifications;
    result.lmrFalseFailLows = context.lmrFalseFailLows;
    result.lmrFailLowVerificationNodes = context.lmrFailLowVerificationNodes;
    result.lmrFalseFailLowTraces = std::move(context.lmrFalseFailLowTraces);
    return result;
}

} // namespace knightfall
