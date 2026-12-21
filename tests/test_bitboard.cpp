#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>

int main() {

    using namespace knightfall;

    Bitboard board = EMPTY_BB;

    setBit(board, 28);

    assert(getBit(board, 28));
    assert(countBits(board) == 1);

    setBit(board, 35);

    assert(countBits(board) == 2);

    clearBit(board, 28);

    assert(!getBit(board, 28));
    assert(countBits(board) == 1);

    assert(countBits(rankMask(0)) == 8);
    assert(countBits(fileMask(0)) == 8);

    std::cout << "All bitboard tests passed!\n";

    return 0;
}