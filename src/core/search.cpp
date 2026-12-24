
#include "core/search.hpp"

#include "core/draw.hpp"
#include "core/evaluation.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"
#include "core/transposition_table.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace knightfall {

namespace {

inline constexpr int MAX_SEARCH_PLY = 128;
inline constexpr int MAX_HISTORY_SCORE = 16'384;

struct SearchContext {

    std::uint64_t nodes = 0;

    TranspositionTable transpositionTable{16};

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


int evaluateForSideToMove(const Position& position) {

    const int whiteRelativeScore = evaluatePosition(position);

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

int moveOrderingScore(
    const Position& position,
    const Move& move,
    const SearchContext& context,
    int ply,
    const std::optional<Move>& ttMove
) {

    int score = 0;

    // Transposition-table move receives highest priority.
    if (ttMove.has_value() && *ttMove == move) {
        score += 30'000;
    }

    // MVV-LVA capture ordering.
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

        if (isValidPiece(victim) && isValidPiece(attacker)) {

            score += 10'000
                + 10 * pieceOrderingValue(typeOf(victim))
                - pieceOrderingValue(typeOf(attacker));
        }
    }

    // Promotions.
    if (move.isPromotion()) {
        score += 20'000 + pieceOrderingValue(move.promotion);
    }

    // Killer moves.
    if (!move.isCapture() &&
        !move.isPromotion() &&
        ply >= 0 &&
        ply < MAX_SEARCH_PLY) {

        const auto& killers = context.killerMoves[ply];

        if (killers[0].has_value() && *killers[0] == move) {
            score += 5'000;

        } else if (
            killers[1].has_value() && *killers[1] == move
        ) {
            score += 4'000;
        }
    }

    // History heuristic.
    if (!move.isCapture() && !move.isPromotion()) {
        score += getHistoryScore(position, move, context) / 16;
    }

    return score;
}


void orderMoves(
    const Position& position,
    std::vector<Move>& moves,
    const SearchContext& context,
    int ply,
    const std::optional<Move>& ttMove = std::nullopt
) {

    std::stable_sort(
        moves.begin(),
        moves.end(),
        [&](const Move& a, const Move& b) {

            return moveOrderingScore(
                position, a, context, ply, ttMove
            ) > moveOrderingScore(
                position, b, context, ply, ttMove
            );
        }
    );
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

    if (depth <= 0) {

        const int staticScore =
            evaluateForSideToMove(position);

        return claimAvailable
            ? std::max(0, staticScore)
            : staticScore;
    }

    const int originalAlpha = alpha;

    // --------------------------------------------------------
    // TT Probe
    // --------------------------------------------------------

    const TTEntry* ttEntry =
        context.transpositionTable.probe(position.zobristHash);

    std::optional<Move> ttMove = std::nullopt;

    if (ttEntry != nullptr) {

        ttMove = ttEntry->bestMove;

        // Score reuse is restricted to a fresh reversible
        // segment, with no currently available draw claim.
        const bool repetitionSafe =
            history.isAtReversibleBoundary() &&
            !claimAvailable;

        const bool clockCompatible =
            ttEntry->halfmoveClock == position.halfmoveClock;

        if (repetitionSafe &&
            clockCompatible &&
            ttEntry->depth >= depth) {

            const int ttScore =
                scoreFromTT(ttEntry->score, ply);

            if (ttEntry->bound == BoundType::EXACT) {
                return ttScore;
            }

            if (ttEntry->bound == BoundType::LOWERBOUND &&
                ttScore >= beta) {
                return ttScore;
            }

            if (ttEntry->bound == BoundType::UPPERBOUND &&
                ttScore <= alpha) {
                return ttScore;
            }
        }
    }

    // TT move is used for ordering even when its score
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

    for (const Move& move : legalMoves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        const bool irreversible =
            isIrreversibleForRepetition(undo, position);

        history.push(position.zobristHash, irreversible);

        const int score = -negamax(
            position,
            history,
            depth - 1,
            -beta,
            -alpha,
            ply + 1,
            context
        );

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

    if (repetitionSafe) {

        BoundType bound = BoundType::EXACT;

        if (bestScore <= originalAlpha) {

            bound = BoundType::UPPERBOUND;

        } else if (bestScore >= beta) {

            bound = BoundType::LOWERBOUND;
        }

        context.transpositionTable.store(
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
// Root Search
// ============================================================

SearchResult searchBestMove(
    Position& position,
    RepetitionHistory& history,
    int depth
) {

    SearchResult result;

    if (depth < 1 ||
        !history.endsWith(position.zobristHash)) {
        return result;
    }

    result.validHistory = true;

    SearchContext context;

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

    int alpha = -SEARCH_INFINITY;

    const int beta = SEARCH_INFINITY;

    int bestScore = result.drawClaimAvailable
        ? 0
        : -SEARCH_INFINITY;

    for (const Move& move : legalMoves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        const bool irreversible =
            isIrreversibleForRepetition(undo, position);

        history.push(position.zobristHash, irreversible);

        const int score = -negamax(
            position,
            history,
            depth - 1,
            -beta,
            -alpha,
            1,
            context
        );

        history.pop();

        unmakeMove(position, move, undo);

        if (score > bestScore) {

            bestScore = score;
            result.bestMove = move;
        }

        alpha = std::max(alpha, score);
    }

    result.score = bestScore;
    result.nodesSearched = context.nodes;

    return result;
}

} // namespace knightfall

