
#include "core/zobrist.hpp"

#include "core/bitboard.hpp"

#include <array>
#include <cassert>
#include <cstdint>

namespace knightfall {

namespace {

struct ZobristKeys {

    // 12 piece types × 64 squares.
    std::array<std::array<ZobristKey, 64>, 12> pieceSquare{};

    // Side to move.
    ZobristKey sideToMove = 0;

    // 16 possible castling-right combinations.
    std::array<ZobristKey, 16> castling{};

    // 8 possible en-passant files.
    std::array<ZobristKey, 8> enPassant{};

};

// SplitMix64 pseudo-random number generator.
ZobristKey splitMix64(ZobristKey& state) {

    ZobristKey z = (state += 0x9E3779B97F4A7C15ULL);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;

    return z ^ (z >> 31);
}

// Generate all Zobrist keys deterministically.
ZobristKeys generateZobristKeys() {

    ZobristKeys keys;

    ZobristKey seed = 0x123456789ABCDEF0ULL;

    for (int piece = 0; piece < 12; ++piece) {

        for (int square = 0; square < 64; ++square) {

            keys.pieceSquare[piece][square] =
                splitMix64(seed);
        }
    }

    keys.sideToMove = splitMix64(seed);

    for (int i = 0; i < 16; ++i) {
        keys.castling[i] = splitMix64(seed);
    }

    for (int i = 0; i < 8; ++i) {
        keys.enPassant[i] = splitMix64(seed);
    }

    return keys;
}

// Generated once and reused.
const ZobristKeys ZOBRIST = generateZobristKeys();

}

// -------------------------------------------------
// Complete Zobrist hash calculation
// -------------------------------------------------

ZobristKey computeZobristHash(const Position& position) {

    ZobristKey hash = 0;

    // 1. Piece-square combinations.
    for (int piece = 0; piece < 12; ++piece) {

        Bitboard pieceBoard = position.board.pieces[piece];

        for (int square = 0; square < 64; ++square) {

            if ((pieceBoard & squareBB(square)) != EMPTY_BB) {

                hash ^= ZOBRIST.pieceSquare[piece][square];
            }
        }
    }

    // 2. Side to move.
    if (position.sideToMove == Color::BLACK) {

        hash ^= ZOBRIST.sideToMove;
    }

    // 3. Castling rights.
    hash ^= ZOBRIST.castling[position.castlingRights & 0x0F];

    // 4. En-passant file.
    if (position.enPassantSquare >= 0 &&
        position.enPassantSquare < 64) {

        const int file = position.enPassantSquare % 8;

        hash ^= ZOBRIST.enPassant[file];
    }

    return hash;
}

// -------------------------------------------------
// Individual Zobrist key accessors
// -------------------------------------------------

ZobristKey zobristPieceSquareKey(int pieceIndex, int square) {

    assert(pieceIndex >= 0 && pieceIndex < 12);
    assert(square >= 0 && square < 64);

    return ZOBRIST.pieceSquare[pieceIndex][square];
}

ZobristKey zobristSideToMoveKey() {

    return ZOBRIST.sideToMove;
}

ZobristKey zobristCastlingKey(std::uint8_t rights) {

    assert(rights <= 15);

    return ZOBRIST.castling[rights];
}

ZobristKey zobristEnPassantKey(int file) {

    assert(file >= 0 && file < 8);

    return ZOBRIST.enPassant[file];
}

}
