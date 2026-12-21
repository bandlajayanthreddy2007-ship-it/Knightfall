
#pragma once

#include "position.hpp"
#include "move.hpp"

#include <vector>

namespace knightfall {

// Returns true if the given square is attacked by the specified color.
bool isSquareAttacked(
    const Board& board,
    Square square,
    Color attacker
);

// Generates pseudo-legal moves for the side to move.
std::vector<Move> generatePseudoLegalMoves(
    const Position& position
);

// Returns true if the specified side's king is under attack.
bool isKingInCheck(
    const Position& position,
    Color color
);

// Generates only legal moves for the side to move.
std::vector<Move> generateLegalMoves(
    Position& position
);

}

