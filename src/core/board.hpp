
#pragma once

#include "types.hpp"
#include "bitboard.hpp"

#include <array>
#include <string>

namespace knightfall {

struct Board {

    // Individual piece bitboards
    // Index 0-5: White pieces
    // Index 6-11: Black pieces

    std::array<Bitboard, 12> pieces{};

    // Aggregate occupancy

    Bitboard whiteOccupancy = EMPTY_BB;
    Bitboard blackOccupancy = EMPTY_BB;
    Bitboard allOccupancy = EMPTY_BB;

    // Board operations

    void clear();

    void setStartingPosition();

    void updateOccupancy();

    std::string toString() const;
};

}
