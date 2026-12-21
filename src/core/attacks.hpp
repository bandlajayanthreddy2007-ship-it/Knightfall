
#pragma once

#include "types.hpp"

namespace knightfall {

Bitboard pawnAttacks(Color color, Square sq);
Bitboard knightAttacks(Square sq);
Bitboard kingAttacks(Square sq);

Bitboard bishopAttacks(Square sq, Bitboard occupancy);
Bitboard rookAttacks(Square sq, Bitboard occupancy);
Bitboard queenAttacks(Square sq, Bitboard occupancy);

}



