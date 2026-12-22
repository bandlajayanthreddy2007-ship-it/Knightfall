
#include "core/game_state.hpp"
#include "core/movegen.hpp"

namespace knightfall {

GameState evaluateGameState(
    const Position& position,
    const RepetitionHistory& history
) {

    GameState state;

    // Work on a copy because generateLegalMoves()
    // requires a non-const Position reference.
    Position positionCopy = position;

    const bool inCheck =
        isKingInCheck(position, position.sideToMove);

    const bool hasLegalMoves =
        !generateLegalMoves(positionCopy).empty();

    // --------------------------------------------------------
    // 1. Checkmate and stalemate
    // --------------------------------------------------------

    if (!hasLegalMoves) {

        if (inCheck) {
            state.status = GameStatus::CHECKMATE;
        } else {
            state.status = GameStatus::STALEMATE;
        }

        return state;
    }

    // --------------------------------------------------------
    // 2. Automatic draw rules
    // --------------------------------------------------------

    if (isSeventyFiveMoveRuleDraw(position)) {
        state.status = GameStatus::DRAW_SEVENTY_FIVE_MOVE;
        return state;
    }

    if (isInsufficientMaterial(position)) {
        state.status = GameStatus::DRAW_INSUFFICIENT_MATERIAL;
        return state;
    }

    // --------------------------------------------------------
    // 3. Claimable draw rules
    // --------------------------------------------------------

    state.canClaimThreefoldRepetition =
        isThreefoldRepetitionDraw(history);

    state.canClaimFiftyMoveRule =
        isFiftyMoveRuleDraw(position);

    // --------------------------------------------------------
    // 4. Non-terminal position
    // --------------------------------------------------------

    state.status = inCheck
        ? GameStatus::CHECK
        : GameStatus::ONGOING;

    return state;
}

}
