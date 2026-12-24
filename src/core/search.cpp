
#include "core/search.hpp"

#include "core/draw.hpp"
#include "core/evaluation.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"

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

    // Two killer moves are stored for every search ply.
    std::array<
        std::array<std::optional<Move>, 2>,
        MAX_SEARCH_PLY
    > killerMoves{};

    // History scores indexed by:
    // [side to move][origin square][destination square].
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
// Move Ordering: MVV-LVA, Promotions, Killers and History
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
    const Bitboard mask = Bitboard{1} << squareIndex(square);

    for (int i = 0; i < 12; ++i) {
        if ((position.board.pieces[i] & mask) != 0) {
            return static_cast<Piece>(i + 1);
        }
    }

    return Piece::NONE;
}

// ------------------------------------------------------------
// Killer Heuristic
// ------------------------------------------------------------

void storeKillerMove(
    SearchContext& context,
    int ply,
    const Move& move
) {
    if (ply < 0 || ply >= MAX_SEARCH_PLY) {
        return;
    }

    auto& killers = context.killerMoves[ply];

    // Don't store the same move twice.
    if (killers[0].has_value() && *killers[0] == move) {
        return;
    }

    if (killers[1].has_value() && *killers[1] == move) {
        return;
    }

    // Most recently encountered killer becomes first killer.
    killers[1] = killers[0];
    killers[0] = move;
}

// ------------------------------------------------------------
// History Heuristic
// ------------------------------------------------------------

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

    // Limit the bonus to avoid excessively large updates.
    const int boundedDepth = std::min(depth, 20);
    const int bonus = boundedDepth * boundedDepth;

    int& currentScore =
        context.historyScores[side][from][to];

    // Gravity update keeps the history score bounded.
    currentScore += bonus -
        (currentScore * bonus / MAX_HISTORY_SCORE);
}

// ------------------------------------------------------------
// Combined Move Ordering Score
// ------------------------------------------------------------

int moveOrderingScore(
    const Position& position,
    const Move& move,
    const SearchContext& context,
    int ply
) {
    int score = 0;

    // Captures: MVV-LVA.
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

    // Promotions receive a high priority.
    if (move.isPromotion()) {
        score += 20'000 + pieceOrderingValue(move.promotion);
    }

    // Killer moves apply only to quiet, non-promotion moves.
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

    // History scores influence quiet move ordering.
    if (!move.isCapture() && !move.isPromotion()) {
        score += getHistoryScore(position, move, context) / 16;
    }

    return score;
}

void orderMoves(
    const Position& position,
    std::vector<Move>& moves,
    const SearchContext& context,
    int ply
) {
    std::stable_sort(
        moves.begin(),
        moves.end(),
        [&](const Move& a, const Move& b) {
            return moveOrderingScore(position, a, context, ply) >
                   moveOrderingScore(position, b, context, ply);
        }
    );
}

// ============================================================
// Negamax Search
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

    std::vector<Move> legalMoves = generateLegalMoves(position);

    orderMoves(position, legalMoves, context, ply);

    const bool inCheck = isKingInCheck(position, position.sideToMove);

    if (legalMoves.empty()) {
        return inCheck ? -SEARCH_MATE_SCORE + ply : 0;
    }

    if (isAutomaticDraw(position)) {
        return 0;
    }

    const bool claimAvailable = canClaimDraw(position, history);

    if (depth <= 0) {
        const int staticScore = evaluateForSideToMove(position);
        return claimAvailable ? std::max(0, staticScore) : staticScore;
    }

    int bestScore = claimAvailable ? 0 : -SEARCH_INFINITY;

    if (claimAvailable) {
        alpha = std::max(alpha, 0);

        if (alpha >= beta) {
            return 0;
        }
    }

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
        }

        alpha = std::max(alpha, score);

        if (alpha >= beta) {

            // Only quiet, non-promotion moves update
            // Killer and History Heuristics.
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

    if (depth < 1 || !history.endsWith(position.zobristHash)) {
        return result;
    }

    result.validHistory = true;

    SearchContext context;

    std::vector<Move> legalMoves = generateLegalMoves(position);

    orderMoves(position, legalMoves, context, 0);

    const bool inCheck = isKingInCheck(position, position.sideToMove);

    if (legalMoves.empty()) {
        result.score = inCheck ? -SEARCH_MATE_SCORE : 0;
        return result;
    }

    if (isAutomaticDraw(position)) {
        result.score = 0;
        return result;
    }

    result.drawClaimAvailable = canClaimDraw(position, history);

    int alpha = -SEARCH_INFINITY;
    const int beta = SEARCH_INFINITY;

    int bestScore = result.drawClaimAvailable ? 0 : -SEARCH_INFINITY;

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

