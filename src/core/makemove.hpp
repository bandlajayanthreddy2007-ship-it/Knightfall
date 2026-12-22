
#pragma once

#include "position.hpp"
#include "move.hpp"

#include <cstdint>

namespace knightfall {

// Stores information required to restore the previous position.
struct UndoInfo {

    Piece movedPiece = Piece::NONE;
    Piece capturedPiece = Piece::NONE;

    int capturedSquare = -1;

    Color previousSideToMove = Color::WHITE;
    std::uint8_t previousCastlingRights = 0;
    int previousEnPassantSquare = -1;
    int previousHalfmoveClock = 0;
    int previousFullmoveNumber = 1;

    // Previous Zobrist hash for exact restoration.
    std::uint64_t previousZobristHash = 0;
};


// Executes a move and records information needed to reverse it.
void makeMove(
    Position& position,
    const Move& move,
    UndoInfo& undo
);


// Reverses a previously executed move.
void unmakeMove(
    Position& position,
    const Move& move,
    const UndoInfo& undo
);

}


