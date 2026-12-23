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

    // Generate legal moves before checking automatic draws. Checkmate takes
    // precedence over the automatic 75-move draw.
    std::vector<Move> legalMoves = generateLegalMoves(position);
    const bool inCheck = isKingInCheck(position, position.sideToMove);

    if (legalMoves.empty()) {
        return inCheck ? -SEARCH_MATE_SCORE + ply : 0;
    }

    if (isAutomaticDraw(position)) {
        return 0;
    }

    // A claimable draw is an available zero-score option, not a forced draw.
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

    // A draw claim is available immediately at the root. It remains an
    // option unless a searched move scores better than zero.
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
