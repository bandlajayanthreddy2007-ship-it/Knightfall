
#include "core/attacks.hpp"
#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>

using namespace knightfall;

// Test knight attack generation
void testKnightAttacks() {

    // Central square: d4
    Bitboard attacks = knightAttacks(Square::D4);
    assert(countBits(attacks) == 8);

    // Corner square: a1
    attacks = knightAttacks(Square::A1);
    assert(countBits(attacks) == 2);

    // Edge square: b1
    attacks = knightAttacks(Square::B1);
    assert(countBits(attacks) == 3);

    std::cout << "[PASS] Knight attacks\n";
}

// Test king attack generation
void testKingAttacks() {

    // Central square: d4
    Bitboard attacks = kingAttacks(Square::D4);
    assert(countBits(attacks) == 8);

    // Corner square: a1
    attacks = kingAttacks(Square::A1);
    assert(countBits(attacks) == 3);

    // Edge square: e1
    attacks = kingAttacks(Square::E1);
    assert(countBits(attacks) == 5);

    std::cout << "[PASS] King attacks\n";
}

// Test runner
int main() {

    std::cout << "\nKnightfall Attack Tests\n\n";

    testKnightAttacks();

    testKingAttacks();

    std::cout << "\nAll attack tests passed!\n";

    return 0;
}

