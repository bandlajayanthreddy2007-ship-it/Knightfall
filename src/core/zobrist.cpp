
#include "core/zobrist.hpp"
#include "core/bitboard.hpp"

#include <array>
#include <cassert>
#include <cstdint>

namespace knightfall {

namespace {

struct ZobristKeys {

    std::array<std::array<ZobristKey, 64>, 12> pieceSquare{};
    ZobristKey sideToMove = 0;
    std::array<ZobristKey, 16> castling{};
    std::array<ZobristKey, 8> enPassant{};
};


// ============================================================
// SPLITMIX64
// ============================================================

ZobristKey splitMix64(ZobristKey& state) {

    ZobristKey z = (state += 0x9E3779B97F4A7C15ULL);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;

    return z ^ (z >> 31);
}


// ============================================================
// GENERATE ZOBRIST KEYS
// ============================================================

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

const ZobristKeys ZOBRIST = generateZobristKeys();


// ============================================================
// LOCAL BOARD HELPERS
// ============================================================

// Piece indices:
// 0-5 = White pawn, knight, bishop, rook, queen, king
// 6-11 = Black pawn, knight, bishop, rook, queen, king

int pieceIndexAt(const Board& board, int square) {

    const Bitboard mask = Bitboard{1} << square;

    for (int i = 0; i < 12; ++i) {
        if (board.pieces[i] & mask) {
            return i;
        }
    }

    return -1;
}


bool isSquareAttackedLocally(
    const Board& board,
    int target,
    Color attacker
) {

    const int targetFile = target % 8;
    const int targetRank = target / 8;

    const int base = attacker == Color::WHITE ? 0 : 6;

    // --------------------------------------------------------
    // Pawn attacks
    // --------------------------------------------------------

    const int pawnRank =
        targetRank + (attacker == Color::WHITE ? -1 : 1);

    if (pawnRank >= 0 && pawnRank < 8) {

        for (int df : {-1, 1}) {

            const int file = targetFile + df;

            if (file < 0 || file >= 8) {
                continue;
            }

            const int square = pawnRank * 8 + file;

            if (board.pieces[base] &
                (Bitboard{1} << square)) {
                return true;
            }
        }
    }


    // --------------------------------------------------------
    // Knight attacks
    // --------------------------------------------------------

    constexpr int knightOffsets[8][2] = {
        { 1,  2}, { 2,  1},
        { 2, -1}, { 1, -2},
        {-1, -2}, {-2, -1},
        {-2,  1}, {-1,  2}
    };

    for (const auto& offset : knightOffsets) {

        const int file = targetFile + offset[0];
        const int rank = targetRank + offset[1];

        if (file < 0 || file >= 8 ||
            rank < 0 || rank >= 8) {
            continue;
        }

        const int square = rank * 8 + file;

        if (board.pieces[base + 1] &
            (Bitboard{1} << square)) {
            return true;
        }
    }


    // --------------------------------------------------------
    // King attacks
    // --------------------------------------------------------

    for (int df = -1; df <= 1; ++df) {
        for (int dr = -1; dr <= 1; ++dr) {

            if (df == 0 && dr == 0) {
                continue;
            }

            const int file = targetFile + df;
            const int rank = targetRank + dr;

            if (file < 0 || file >= 8 ||
                rank < 0 || rank >= 8) {
                continue;
            }

            const int square = rank * 8 + file;

            if (board.pieces[base + 5] &
                (Bitboard{1} << square)) {
                return true;
            }
        }
    }


    // --------------------------------------------------------
    // Bishop, rook and queen attacks
    // --------------------------------------------------------

    constexpr int directions[8][2] = {
        { 1,  0}, {-1,  0},
        { 0,  1}, { 0, -1},
        { 1,  1}, { 1, -1},
        {-1,  1}, {-1, -1}
    };

    for (int d = 0; d < 8; ++d) {

        const bool diagonal = d >= 4;

        int file = targetFile + directions[d][0];
        int rank = targetRank + directions[d][1];

        while (file >= 0 && file < 8 &&
               rank >= 0 && rank < 8) {

            const int square = rank * 8 + file;
            const int piece = pieceIndexAt(board, square);

            if (piece != -1) {

                // Ignore pieces belonging to the other side.
                if (piece >= base && piece < base + 6) {

                    const int type = piece - base;

                    if (type == 4 || // Queen
                        (diagonal && type == 2) ||
                        (!diagonal && type == 3)) {
                        return true;
                    }
                }

                // First occupied square blocks the ray.
                break;
            }

            file += directions[d][0];
            rank += directions[d][1];
        }
    }

    return false;
}


bool kingIsSafeLocally(
    const Board& board,
    Color color
) {

    const int kingIndex =
        color == Color::WHITE ? 5 : 11;

    int kingSquare = -1;
    int kingCount = 0;

    for (int square = 0; square < 64; ++square) {

        if (board.pieces[kingIndex] &
            (Bitboard{1} << square)) {

            kingSquare = square;
            ++kingCount;
        }
    }

    if (kingCount != 1) {
        return false;
    }

    const Color enemy =
        color == Color::WHITE
        ? Color::BLACK
        : Color::WHITE;

    return !isSquareAttackedLocally(
        board,
        kingSquare,
        enemy
    );
}

} // anonymous namespace


// ============================================================
// LEGAL EN-PASSANT AVAILABILITY
// ============================================================

bool hasLegalEnPassantCapture(const Position& position) {

    const int epSquare = position.enPassantSquare;

    if (epSquare < 0 || epSquare >= 64) {
        return false;
    }

    const Color us = position.sideToMove;

    const int ownPawnIndex =
        us == Color::WHITE ? 0 : 6;

    const int enemyPawnIndex =
        us == Color::WHITE ? 6 : 0;

    const int direction =
        us == Color::WHITE ? 8 : -8;

    const int expectedEpRank =
        us == Color::WHITE ? 5 : 2;

    const int expectedPawnRank =
        us == Color::WHITE ? 4 : 3;

    if (epSquare / 8 != expectedEpRank) {
        return false;
    }

    const int capturedSquare = epSquare - direction;

    if (capturedSquare < 0 || capturedSquare >= 64) {
        return false;
    }

    const Bitboard targetMask =
        Bitboard{1} << epSquare;

    const Bitboard capturedMask =
        Bitboard{1} << capturedSquare;

    if (position.board.allOccupancy & targetMask) {
        return false;
    }

    if (!(position.board.pieces[enemyPawnIndex] &
          capturedMask)) {
        return false;
    }

    // Examine both possible adjacent capturing pawns.
    for (int df : {-1, 1}) {

        const int fromFile = epSquare % 8 - df;

        if (fromFile < 0 || fromFile >= 8) {
            continue;
        }

        const int from =
            expectedPawnRank * 8 + fromFile;

        const Bitboard fromMask =
            Bitboard{1} << from;

        if (!(position.board.pieces[ownPawnIndex] &
              fromMask)) {
            continue;
        }

        // Simulate the en-passant capture.
        Board temp = position.board;

        temp.pieces[ownPawnIndex] &= ~fromMask;
        temp.pieces[enemyPawnIndex] &= ~capturedMask;
        temp.pieces[ownPawnIndex] |= targetMask;

        // Check whether our king remains safe.
        if (kingIsSafeLocally(temp, us)) {
            return true;
        }
    }

    return false;
}


// ============================================================
// COMPLETE ZOBRIST HASH CALCULATION
// ============================================================

ZobristKey computeZobristHash(const Position& position) {

    ZobristKey hash = 0;

    // 1. Piece-square combinations.
    for (int piece = 0; piece < 12; ++piece) {

        Bitboard pieceBoard = position.board.pieces[piece];

        while (pieceBoard != EMPTY_BB) {

            const int square = popLSB(pieceBoard);

            hash ^= ZOBRIST.pieceSquare[piece][square];
        }
    }

    // 2. Side to move.
    if (position.sideToMove == Color::BLACK) {
        hash ^= ZOBRIST.sideToMove;
    }

    // 3. Castling rights.
    hash ^= ZOBRIST.castling[
        position.castlingRights & 0x0F
    ];

    // 4. En-passant file, only if a legal capture exists.
    if (hasLegalEnPassantCapture(position)) {

        hash ^= ZOBRIST.enPassant[
            position.enPassantSquare % 8
        ];
    }

    return hash;
}


// ============================================================
// INDIVIDUAL ZOBRIST KEY ACCESSORS
// ============================================================

ZobristKey zobristPieceSquareKey(
    int pieceIndex,
    int square
) {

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
