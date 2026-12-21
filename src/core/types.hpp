
#pragma once

#include <cstdint>

namespace knightfall {

// Fundamental data types

using Bitboard = std::uint64_t;

// Chess colors

enum class Color : std::uint8_t {
    WHITE = 0,
    BLACK = 1
};

// Types of chess pieces

enum class PieceType : std::uint8_t {
    PAWN = 0,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING
};

// Individual pieces

enum class Piece : std::uint8_t {
    NONE = 0,

    W_PAWN,
    W_KNIGHT,
    W_BISHOP,
    W_ROOK,
    W_QUEEN,
    W_KING,

    B_PAWN,
    B_KNIGHT,
    B_BISHOP,
    B_ROOK,
    B_QUEEN,
    B_KING
};

constexpr bool isValidPiece(Piece p) {
    return p != Piece::NONE;
}

// Chessboard squares
// A1 = 0, H8 = 63

enum class Square : std::uint8_t {
    A1 = 0, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8
};

// Square utilities

constexpr int squareIndex(Square sq) {
    return static_cast<int>(sq);
}

constexpr int fileOf(Square sq) {
    return squareIndex(sq) % 8;
}

constexpr int rankOf(Square sq) {
    return squareIndex(sq) / 8;
}

// Piece utilities

constexpr int pieceIndex(Piece p) {
    return static_cast<int>(p) - 1;
}

constexpr Color colorOf(Piece p) {
    return static_cast<int>(p) <= 6
        ? Color::WHITE
        : Color::BLACK;
}

constexpr PieceType typeOf(Piece p) {
    return static_cast<PieceType>(
        (static_cast<int>(p) - 1) % 6
    );
}

}

