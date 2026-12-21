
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
}


int main() {

    testStartingPosition();
    testCastlingRights();
    testEnPassantSquare();
    testPositionReset();

    std::cout << "All Knightfall position tests passed!\n";

    return EXIT_SUCCESS;
}
