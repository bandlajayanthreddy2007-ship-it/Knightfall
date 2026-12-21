
#pragma once

#include "position.hpp"

#include <cstdint>

namespace knightfall {

using ZobristKey = std::uint64_t;

// Calculates the complete Zobrist hash of a position.
ZobristKey computeZobristHash(const Position& position);

}
