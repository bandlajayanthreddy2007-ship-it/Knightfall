
#include "core/search.hpp"

#include "core/draw.hpp"
#include "core/evaluation.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace knightfall {

namespace {

struct SearchContext {
    std::uint64_t nodes = 0;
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
// Move Ordering: MVV-LVA and Promotions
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

int moveOrderingScore(const Position& position, const Move& move) {
    int score = 0;

    // MVV-LVA capture scoring.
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

    // Promotion priority.
    if (move.isPromotion()) {
        score += 20'000 + pieceOrderingValue(move.promotion);
    }

    return score;
}

void orderMoves(
    const Position& position,
    std::vector<Move>& moves
) {
    std::stable_sort(
        moves.begin(),
        moves.end(),
        [&](const Move& a, const Move& b) {
            return moveOrderingScore(position, a) >
                   moveOrderingScore(position, b);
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

    // Restore move ordering.
    orderMoves(position, legalMoves);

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

    std::vector<Move> legalMoves = generateLegalMoves(position);

    // Restore move ordering at the root too.
    orderMoves(position, legalMoves);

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

    SearchContext context;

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
