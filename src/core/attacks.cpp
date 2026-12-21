
#include "core/attacks.hpp"
#include "core/bitboard.hpp"

// Knight movement offsets
constexpr int KNIGHT_MOVES[8][2] = {
    {-2, -1},
    {-2,  1},
    {-1, -2},
    {-1,  2},
    { 1, -2},
    { 1,  2},
    { 2, -1},
    { 2,  1}
};

// King movement offsets
constexpr int KING_MOVES[8][2] = {
    {-1, -1},
    {-1,  0},
    {-1,  1},
    { 0, -1},
    { 0,  1},
    { 1, -1},
    { 1,  0},
    { 1,  1}
};

namespace knightfall {

// Generate knight attacks
Bitboard knightAttacks(Square sq) {

    Bitboard attacks = EMPTY_BB;

    const int rank = rankOf(sq);
    const int file = fileOf(sq);

    for (const auto& move : KNIGHT_MOVES) {

        const int targetRank = rank + move[0];
        const int targetFile = file + move[1];

        if (targetRank >= 0 && targetRank < 8 &&
            targetFile >= 0 && targetFile < 8) {

            const int targetSquare =
                targetRank * 8 + targetFile;

            setBit(attacks, targetSquare);
        }
    }

    return attacks;
}

// Generate king attacks
Bitboard kingAttacks(Square sq) {

    Bitboard attacks = EMPTY_BB;

    const int rank = rankOf(sq);
    const int file = fileOf(sq);

    for (const auto& move : KING_MOVES) {

        const int targetRank = rank + move[0];
        const int targetFile = file + move[1];

        if (targetRank >= 0 && targetRank < 8 &&
            targetFile >= 0 && targetFile < 8) {

            const int targetSquare =
                targetRank * 8 + targetFile;

            setBit(attacks, targetSquare);
        }
    }

    return attacks;
}

}

