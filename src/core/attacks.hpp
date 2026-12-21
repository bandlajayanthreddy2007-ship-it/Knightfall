
#pragma once

#include "types.hpp"

namespace knightfall {

// Generate all squares attacked by a knight
Bitboard knightAttacks(Square sq);

// Generate all squares attacked by a king
Bitboard kingAttacks(Square sq);

}

