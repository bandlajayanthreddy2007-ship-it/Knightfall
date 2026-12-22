
#pragma once

#include "position.hpp"

#include <cstdint>

namespace knightfall {

using ZobristKey = std::uint64_t;

// Calculates the complete Zobrist hash of a position.
ZobristKey computeZobristHash(const Position& position);

// Access individual Zobrist keys for incremental hashing.
ZobristKey zobristPieceSquareKey(int pieceIndex, int square);

ZobristKey zobristSideToMoveKey();

ZobristKey zobristCastlingKey(std::uint8_t rights);

ZobristKey zobristEnPassantKey(int file);

}


