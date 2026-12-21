
#include "core/position.hpp"

#include <cassert>

namespace knightfall {

void Position::setStartingPosition() {

    board.setStartingPosition();

    sideToMove = Color::WHITE;
    castlingRights = ALL_CASTLING_RIGHTS;
    enPassantSquare = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;
}

bool Position::hasCastlingRight(std::uint8_t right) const {

    return (castlingRights & right) != 0;
}

void Position::clearCastlingRight(std::uint8_t right) {

    castlingRights &= static_cast<std::uint8_t>(~right);
}

void Position::setEnPassantSquare(int square) {

    assert(square >= 0 && square < 64);

    enPassantSquare = square;
}

void Position::clearEnPassantSquare() {

    enPassantSquare = -1;
}

}
