
#include "core/zobrist.hpp"
#include "core/position.hpp"

#include <cstdlib>
#include <iostream>

using namespace knightfall;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition             \
                      << " at line " << __LINE__ << '\n';     \
            std::exit(EXIT_FAILURE);                          \
        }                                                     \
    } while (false)


// Test 1: Deterministic hashing.
void testDeterministicHash() {

    Position position;
    position.setStartingPosition();

    ZobristKey hash1 = computeZobristHash(position);
    ZobristKey hash2 = computeZobristHash(position);

    CHECK(hash1 == hash2);

    std::cout << "[PASS] Deterministic hashing\n";
}


// Test 2: Different piece-square arrangements.
void testPieceSquareHashing() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    // Move the white pawn from e2 to e3 in the test position.
    position2.board.pieces[0] &= ~squareBB(12);
    position2.board.pieces[0] |= squareBB(20);

    position2.board.updateOccupancy();

    ZobristKey hash1 = computeZobristHash(position1);
    ZobristKey hash2 = computeZobristHash(position2);

    CHECK(hash1 != hash2);

    std::cout << "[PASS] Piece-square hashing\n";
}


// Test 3: Side-to-move affects the hash.
void testSideToMoveHashing() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    position2.sideToMove = Color::BLACK;

    CHECK(
        computeZobristHash(position1) !=
        computeZobristHash(position2)
    );

    std::cout << "[PASS] Side-to-move hashing\n";
}


// Test 4: Castling rights affect the hash.
void testCastlingHashing() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    position2.clearCastlingRight(WHITE_KING_SIDE);

    CHECK(
        computeZobristHash(position1) !=
        computeZobristHash(position2)
    );

    std::cout << "[PASS] Castling-right hashing\n";
}


// Test 5: En-passant file affects the hash.
void testEnPassantHashing() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    position2.enPassantSquare = 20; // e3

    CHECK(
        computeZobristHash(position1) !=
        computeZobristHash(position2)
    );

    std::cout << "[PASS] En-passant hashing\n";
}


// Test 6: En-passant rank does not affect the hash.
void testSameEnPassantFile() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    position1.enPassantSquare = 20; // e3
    position2.enPassantSquare = 44; // e6

    CHECK(
        computeZobristHash(position1) ==
        computeZobristHash(position2)
    );

    std::cout << "[PASS] En-passant file representation\n";
}


// Test 7: Different castling configurations.
void testDifferentCastlingConfigurations() {

    Position position1;
    position1.setStartingPosition();

    Position position2 = position1;

    position2.castlingRights = 0;

    CHECK(
        computeZobristHash(position1) !=
        computeZobristHash(position2)
    );

    std::cout << "[PASS] Different castling configurations\n";
}


int main() {

    std::cout << "\nKnightfall Zobrist Tests\n\n";

    testDeterministicHash();
    testPieceSquareHashing();
    testSideToMoveHashing();
    testCastlingHashing();
    testEnPassantHashing();
    testSameEnPassantFile();
    testDifferentCastlingConfigurations();

    std::cout << "\nAll Knightfall Zobrist tests passed!\n";

    return EXIT_SUCCESS;
}
