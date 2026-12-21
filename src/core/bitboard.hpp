
#pragma once

#include "types.hpp"

#include <bit>
#include <cassert>

namespace knightfall {

// Empty and fully occupied bitboards

constexpr Bitboard EMPTY_BB = 0ULL;
constexpr Bitboard FULL_BB = ~0ULL;

// Generate a bitboard containing one square

constexpr Bitboard squareBB(int square) {
    assert(square >= 0 && square < 64);
    return 1ULL << square;
}

// Set a particular square

constexpr void setBit(Bitboard& board, int square) {
    board |= squareBB(square);
}

// Clear a particular square

constexpr void clearBit(Bitboard& board, int square) {
    board &= ~squareBB(square);
}

// Check whether a square is occupied

constexpr bool getBit(Bitboard board, int square) {
    return (board & squareBB(square)) != 0;
}

// Count occupied squares

constexpr int countBits(Bitboard board) {
    return std::popcount(board);
}

// Generate file masks

constexpr Bitboard fileMask(int file) {
    assert(file >= 0 && file < 8);
    return 0x0101010101010101ULL << file;
}

// Generate rank masks

constexpr Bitboard rankMask(int rank) {
    assert(rank >= 0 && rank < 8);
    return 0xFFULL << (rank * 8);
}

// Extract and remove the least significant set bit.
// Returns its square index.

inline int popLSB(Bitboard& board) {
    assert(board != EMPTY_BB);

    const int square = std::countr_zero(board);

    board &= board - 1;

    return square;
}

}
