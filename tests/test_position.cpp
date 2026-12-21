
#include "core/position.hpp"
#include "core/bitboard.hpp"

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


void testStartingPosition() {

    Position position;

    position.setStartingPosition();

    CHECK(position.sideToMove == Color::WHITE);
    CHECK(position.castlingRights == ALL_CASTLING_RIGHTS);
    CHECK(position.enPassantSquare == -1);
    CHECK(position.halfmoveClock == 0);
    CHECK(position.fullmoveNumber == 1);
    CHECK(countBits(position.board.allOccupancy) == 32);

    CHECK(position.validate().isValid());
}


void testCastlingRights() {

    Position position;

    position.setStartingPosition();

    CHECK(position.hasCastlingRight(WHITE_KING_SIDE));
    CHECK(position.hasCastlingRight(WHITE_QUEEN_SIDE));
    CHECK(position.hasCastlingRight(BLACK_KING_SIDE));
    CHECK(position.hasCastlingRight(BLACK_QUEEN_SIDE));

    position.clearCastlingRight(WHITE_KING_SIDE);

    CHECK(!position.hasCastlingRight(WHITE_KING_SIDE));

    CHECK(position.hasCastlingRight(WHITE_QUEEN_SIDE));
    CHECK(position.hasCastlingRight(BLACK_KING_SIDE));
    CHECK(position.hasCastlingRight(BLACK_QUEEN_SIDE));
}


void testEnPassantSquare() {

    Position position;

    position.setStartingPosition();

    CHECK(position.enPassantSquare == -1);

    // E3 has square index 20.
    position.setEnPassantSquare(20);

    CHECK(position.enPassantSquare == 20);

    position.clearEnPassantSquare();

    CHECK(position.enPassantSquare == -1);
}


void testPositionReset() {

    Position position;

    position.setStartingPosition();

    position.sideToMove = Color::BLACK;
    position.clearCastlingRight(WHITE_KING_SIDE);
    position.setEnPassantSquare(20);
    position.halfmoveClock = 12;
    position.fullmoveNumber = 8;

    position.setStartingPosition();

    CHECK(position.sideToMove == Color::WHITE);
    CHECK(position.castlingRights == ALL_CASTLING_RIGHTS);
    CHECK(position.enPassantSquare == -1);
    CHECK(position.halfmoveClock == 0);
    CHECK(position.fullmoveNumber == 1);

    CHECK(position.validate().isValid());
}


// -------------------------------------------------
// Validation tests
// -------------------------------------------------

void testValidStartingPosition() {

    Position position;
    position.setStartingPosition();

    ValidationResult result = position.validate();

    CHECK(result.isValid());
    CHECK(result.errors.empty());
}


void testMissingKing() {

    Position position;
    position.setStartingPosition();

    position.board.pieces[5] = EMPTY_BB;
    position.board.updateOccupancy();

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
    CHECK(!result.errors.empty());
}


void testOverlappingPieces() {

    Position position;
    position.setStartingPosition();

    // Add a black pawn to a2, where a white pawn already exists.
    position.board.pieces[6] |= squareBB(8);
    position.board.updateOccupancy();

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
}


void testPawnOnBackRank() {

    Position position;

    position.board.clear();

    // Place both kings.
    position.board.pieces[5] = squareBB(4);
    position.board.pieces[11] = squareBB(60);

    // Place a white pawn on a1.
    position.board.pieces[0] = squareBB(0);

    position.board.updateOccupancy();

    position.castlingRights = 0;

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
}


void testAdjacentKings() {

    Position position;

    position.board.clear();

    position.board.pieces[5] = squareBB(4);  // e1
    position.board.pieces[11] = squareBB(12); // e2

    position.board.updateOccupancy();

    position.castlingRights = 0;

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
}


void testInvalidCastlingRights() {

    Position position;
    position.setStartingPosition();

    // Remove the white king-side rook but retain its castling right.
    position.board.pieces[3] &= ~squareBB(7);
    position.board.updateOccupancy();

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
}


void testInvalidEnPassantSquare() {

    Position position;
    position.setStartingPosition();

    // E3 is not a valid en-passant target for White.
    position.setEnPassantSquare(20);

    ValidationResult result = position.validate();

    CHECK(!result.isValid());
}


void testInvalidCounters() {

    Position position;
    position.setStartingPosition();

    position.halfmoveClock = -1;

    ValidationResult result = position.validate();

    CHECK(!result.isValid());

    position.halfmoveClock = 0;
    position.fullmoveNumber = 0;

    result = position.validate();

    CHECK(!result.isValid());
}


void testValidEnPassantPosition() {

    Position position;

    position.board.clear();

    // Kings.
    position.board.pieces[5] = squareBB(4);   // White king e1
    position.board.pieces[11] = squareBB(60); // Black king e8

    // Black pawn on e5 after moving from e7 to e5.
    position.board.pieces[6] = squareBB(36);

    position.board.updateOccupancy();

    position.sideToMove = Color::WHITE;
    position.castlingRights = 0;

    // e6 is the en-passant target square.
    position.setEnPassantSquare(44);

    ValidationResult result = position.validate();

    CHECK(result.isValid());
}


int main() {

    std::cout << "\nKnightfall Position Tests\n\n";

    testStartingPosition();
    testCastlingRights();
    testEnPassantSquare();
    testPositionReset();

    testValidStartingPosition();
    testMissingKing();
    testOverlappingPieces();
    testPawnOnBackRank();
    testAdjacentKings();
    testInvalidCastlingRights();
    testInvalidEnPassantSquare();
    testInvalidCounters();
    testValidEnPassantPosition();

    std::cout << "\nAll Knightfall position tests passed!\n";

    return EXIT_SUCCESS;
}

