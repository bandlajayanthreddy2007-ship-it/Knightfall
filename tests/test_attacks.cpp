
#include "core/attacks.hpp"
#include "core/bitboard.hpp"

#include <cstdlib>
#include <iostream>

using namespace knightfall;


// Tests remain active even when NDEBUG is defined.
#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition             \
                      << " at line " << __LINE__ << '\n';     \
            std::exit(EXIT_FAILURE);                          \
        }                                                     \
    } while (false)


void testPawnAttacks() {

    // White pawn on E4 attacks D5 and F5.
    Bitboard attacks = pawnAttacks(Color::WHITE, Square::E4);

    CHECK(countBits(attacks) == 2);
    CHECK(getBit(attacks, 35)); // D5
    CHECK(getBit(attacks, 37)); // F5

    // Black pawn on E5 attacks D4 and F4.
    attacks = pawnAttacks(Color::BLACK, Square::E5);

    CHECK(countBits(attacks) == 2);
    CHECK(getBit(attacks, 27)); // D4
    CHECK(getBit(attacks, 29)); // F4

    // Edge cases.
    CHECK(countBits(pawnAttacks(Color::WHITE, Square::A4)) == 1);
    CHECK(countBits(pawnAttacks(Color::BLACK, Square::H5)) == 1);

    CHECK(countBits(pawnAttacks(Color::WHITE, Square::A8)) == 0);
    CHECK(countBits(pawnAttacks(Color::BLACK, Square::H1)) == 0);
}


void testKnightAttacks() {

    CHECK(countBits(knightAttacks(Square::D4)) == 8);
    CHECK(countBits(knightAttacks(Square::A1)) == 2);
    CHECK(countBits(knightAttacks(Square::B1)) == 3);
}


void testKingAttacks() {

    CHECK(countBits(kingAttacks(Square::D4)) == 8);
    CHECK(countBits(kingAttacks(Square::A1)) == 3);
    CHECK(countBits(kingAttacks(Square::E1)) == 5);

    // King must not attack its own square.
    CHECK(!getBit(kingAttacks(Square::D4), 27));
}


void testBishopAttacks() {

    // Bishop on D4 with an empty board.
    CHECK(countBits(bishopAttacks(Square::D4, EMPTY_BB)) == 13);

    // Blocker on F6.
    Bitboard occupancy = squareBB(45);
    Bitboard attacks = bishopAttacks(Square::D4, occupancy);

    CHECK(getBit(attacks, 45));   // F6 included
    CHECK(!getBit(attacks, 54));  // G7 excluded
}


void testRookAttacks() {

    // Rook on D4 with an empty board.
    CHECK(countBits(rookAttacks(Square::D4, EMPTY_BB)) == 14);

    // Blocker on D6.
    Bitboard occupancy = squareBB(43);
    Bitboard attacks = rookAttacks(Square::D4, occupancy);

    CHECK(getBit(attacks, 43));   // D6 included
    CHECK(!getBit(attacks, 51));  // D7 excluded
}


void testQueenAttacks() {

    // Queen on D4 with an empty board.
    CHECK(countBits(queenAttacks(Square::D4, EMPTY_BB)) == 27);

    const Bitboard expected =
        bishopAttacks(Square::D4, EMPTY_BB) |
        rookAttacks(Square::D4, EMPTY_BB);

    CHECK(queenAttacks(Square::D4, EMPTY_BB) == expected);
}


void testSlidingEdges() {

    CHECK(countBits(rookAttacks(Square::A1, EMPTY_BB)) == 14);
    CHECK(countBits(bishopAttacks(Square::A1, EMPTY_BB)) == 7);
    CHECK(countBits(queenAttacks(Square::A1, EMPTY_BB)) == 21);
}


int main() {

    testPawnAttacks();
    testKnightAttacks();
    testKingAttacks();
    testBishopAttacks();
    testRookAttacks();
    testQueenAttacks();
    testSlidingEdges();

    std::cout << "All Knightfall attack tests passed!\n";

    return EXIT_SUCCESS;
}


