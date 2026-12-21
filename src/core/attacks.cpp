
#include "core/attacks.hpp"
#include "core/bitboard.hpp"

namespace knightfall {

namespace {

// Pawn offsets: [color][direction][rank/file]
constexpr int PAWN_OFFSETS[2][2][2] = {
    {{1, 1}, {1, -1}},       // White
    {{-1, 1}, {-1, -1}}      // Black
};

// Knight movement offsets
constexpr int KNIGHT_OFFSETS[8][2] = {
    {-2, -1}, {-2, 1},
    {-1, -2}, {-1, 2},
    {1, -2}, {1, 2},
    {2, -1}, {2, 1}
};

// King movement offsets
constexpr int KING_OFFSETS[8][2] = {
    {-1, -1}, {-1, 0}, {-1, 1},
    {0, -1},            {0, 1},
    {1, -1}, {1, 0},    {1, 1}
};

// Bishop diagonal directions
constexpr int BISHOP_DIRECTIONS[4][2] = {
    {-1, -1}, {-1, 1},
    {1, -1},  {1, 1}
};

// Rook horizontal and vertical directions
constexpr int ROOK_DIRECTIONS[4][2] = {
    {-1, 0}, {1, 0},
    {0, -1}, {0, 1}
};


// Generates attacks for pieces with fixed movement offsets.
Bitboard leaperAttacks(
    Square sq,
    const int offsets[][2],
    int count
) {
    Bitboard attacks = EMPTY_BB;

    const int rank = rankOf(sq);
    const int file = fileOf(sq);

    for (int i = 0; i < count; ++i) {

        const int targetRank = rank + offsets[i][0];
        const int targetFile = file + offsets[i][1];

        if (targetRank >= 0 && targetRank < 8 &&
            targetFile >= 0 && targetFile < 8) {

            setBit(attacks, targetRank * 8 + targetFile);
        }
    }

    return attacks;
}


// Generates attacks along sliding directions.
// The first occupied square is included, then the ray stops.
Bitboard slidingAttacks(
    Square sq,
    Bitboard occupancy,
    const int directions[][2],
    int directionCount
) {
    Bitboard attacks = EMPTY_BB;

    const int rank = rankOf(sq);
    const int file = fileOf(sq);

    for (int i = 0; i < directionCount; ++i) {

        int targetRank = rank + directions[i][0];
        int targetFile = file + directions[i][1];

        while (targetRank >= 0 && targetRank < 8 &&
               targetFile >= 0 && targetFile < 8) {

            const int targetSquare = targetRank * 8 + targetFile;

            setBit(attacks, targetSquare);

            if (getBit(occupancy, targetSquare)) {
                break;
            }

            targetRank += directions[i][0];
            targetFile += directions[i][1];
        }
    }

    return attacks;
}

} // anonymous namespace


Bitboard pawnAttacks(Color color, Square sq) {

    const int colorIndex = static_cast<int>(color);

    return leaperAttacks(
        sq,
        PAWN_OFFSETS[colorIndex],
        2
    );
}


Bitboard knightAttacks(Square sq) {
    return leaperAttacks(sq, KNIGHT_OFFSETS, 8);
}


Bitboard kingAttacks(Square sq) {
    return leaperAttacks(sq, KING_OFFSETS, 8);
}


Bitboard bishopAttacks(Square sq, Bitboard occupancy) {

    return slidingAttacks(
        sq,
        occupancy,
        BISHOP_DIRECTIONS,
        4
    );
}


Bitboard rookAttacks(Square sq, Bitboard occupancy) {

    return slidingAttacks(
        sq,
        occupancy,
        ROOK_DIRECTIONS,
        4
    );
}


Bitboard queenAttacks(Square sq, Bitboard occupancy) {

    return bishopAttacks(sq, occupancy) |
           rookAttacks(sq, occupancy);
}

} // namespace knightfall


