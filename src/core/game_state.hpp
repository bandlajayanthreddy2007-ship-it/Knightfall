
#pragma once

#include "position.hpp"
#include "draw.hpp"

namespace knightfall {

enum class GameStatus {
    ONGOING,
    CHECK,
    CHECKMATE,
    STALEMATE,
    DRAW_SEVENTY_FIVE_MOVE,
    DRAW_INSUFFICIENT_MATERIAL
};

struct GameState {

    GameStatus status = GameStatus::ONGOING;

    // Draw claims available to the player.
    bool canClaimThreefoldRepetition = false;
    bool canClaimFiftyMoveRule = false;

    bool isTerminal() const {
        return status == GameStatus::CHECKMATE ||
               status == GameStatus::STALEMATE ||
               status == GameStatus::DRAW_SEVENTY_FIVE_MOVE ||
               status == GameStatus::DRAW_INSUFFICIENT_MATERIAL;
    }
};

GameState evaluateGameState(
    const Position& position,
    const RepetitionHistory& history
);

}
