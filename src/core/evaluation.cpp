#include "core/evaluation.hpp"
#include "core/attacks.hpp"
#include "core/bitboard.hpp"

#include <array>
#include <bit>
#include <cstdlib>

namespace knightfall {

namespace {

constexpr int PAWN_VALUE = 100;
constexpr int KNIGHT_VALUE = 300;
constexpr int BISHOP_VALUE = 320;
constexpr int ROOK_VALUE = 500;
constexpr int QUEEN_VALUE = 900;

constexpr int DOUBLED_PAWN_PENALTY = 15;
constexpr int ISOLATED_PAWN_PENALTY = 15;

constexpr int BISHOP_PAIR_BONUS = 30;
constexpr int BAD_BISHOP_PENALTY = 10;

constexpr int OPEN_FILE_BONUS = 20;
constexpr int SEMI_OPEN_FILE_BONUS = 10;
constexpr int ROOK_SEVENTH_RANK_BONUS = 15;

constexpr int KNIGHT_MOBILITY_WEIGHT = 4;
constexpr int BISHOP_MOBILITY_WEIGHT = 3;
constexpr int ROOK_MOBILITY_WEIGHT = 2;
constexpr int QUEEN_MOBILITY_WEIGHT = 1;

constexpr int KNIGHT_OUTPOST_BONUS = 20;

// King safety weights.
constexpr int PAWN_SHIELD_BONUS = 12;
constexpr int OPEN_KING_FILE_PENALTY = 18;
constexpr int SEMI_OPEN_KING_FILE_PENALTY = 10;
constexpr int KING_SIDE_PLACEMENT_BONUS = 12;
constexpr int PAWN_KING_PRESSURE_WEIGHT = 2;
constexpr int KNIGHT_KING_PRESSURE_WEIGHT = 4;
constexpr int BISHOP_KING_PRESSURE_WEIGHT = 3;
constexpr int ROOK_KING_PRESSURE_WEIGHT = 4;
constexpr int QUEEN_KING_PRESSURE_WEIGHT = 5;
constexpr int KING_KING_PRESSURE_WEIGHT = 2;


// ============================================================
// GENERAL HELPERS
// ============================================================

int centerDistance(int square) {
    const int file = square % 8;
    const int rank = square / 8;

    const int fileDistance = std::abs(2 * file - 7);
    const int rankDistance = std::abs(2 * rank - 7);

    return fileDistance + rankDistance;
}

int relativeSquare(int square, Color color) {
    return color == Color::WHITE ? square : (square ^ 56);
}


// ============================================================
// BASIC PIECE POSITION BONUSES
// ============================================================

int pawnPositionBonus(int square) {
    const int rank = square / 8;
    const int file = square % 8;

    const int advancementBonus = rank * 5;

    const int centralFileBonus =
        (file >= 2 && file <= 5) ? 10 : 0;

    return advancementBonus + centralFileBonus;
}

int knightPositionBonus(int square) {
    return (14 - centerDistance(square)) * 4;
}

int bishopPositionBonus(int square) {
    return (14 - centerDistance(square)) * 2;
}

int rookPositionBonus(int square) {
    return (square / 8) * 2;
}

int queenPositionBonus(int square) {
    return 14 - centerDistance(square);
}


// ============================================================
// PAWN STRUCTURE
// ============================================================

bool isPassedPawn(
    int pawnSquare,
    Bitboard enemyPawns,
    Color color
) {
    // Compare both sides using the same colour-relative coordinates.
    const int pawnRelative = relativeSquare(pawnSquare, color);
    const int pawnFile = pawnRelative % 8;
    const int pawnRank = pawnRelative / 8;

    while (enemyPawns != EMPTY_BB) {
        const int enemySquare = std::countr_zero(enemyPawns);
        enemyPawns &= enemyPawns - 1;

        const int enemyRelative =
            relativeSquare(enemySquare, color);

        const int enemyFile = enemyRelative % 8;
        const int enemyRank = enemyRelative / 8;

        const bool sameOrAdjacentFile =
            std::abs(enemyFile - pawnFile) <= 1;

        const bool enemyPawnAhead =
            enemyRank > pawnRank;

        if (sameOrAdjacentFile && enemyPawnAhead) {
            return false;
        }
    }

    return true;
}

int evaluatePawnStructure(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    Bitboard friendlyPawns = board.pieces[offset];

    const Bitboard enemyPawns =
        board.pieces[color == Color::WHITE ? 6 : 0];

    std::array<int, 8> pawnsPerFile{};

    Bitboard copy = friendlyPawns;

    while (copy != EMPTY_BB) {
        const int square = std::countr_zero(copy);
        copy &= copy - 1;

        const int relative = relativeSquare(square, color);
        ++pawnsPerFile[relative % 8];
    }

    int score = 0;

    // Doubled pawns.
    for (int file = 0; file < 8; ++file) {
        if (pawnsPerFile[file] > 1) {
            score -=
                (pawnsPerFile[file] - 1) *
                DOUBLED_PAWN_PENALTY;
        }
    }

    // Isolated and passed pawns.
    while (friendlyPawns != EMPTY_BB) {
        const int square = std::countr_zero(friendlyPawns);
        friendlyPawns &= friendlyPawns - 1;

        const int relative = relativeSquare(square, color);

        const int file = relative % 8;
        const int rank = relative / 8;

        const bool hasLeftNeighbour =
            file > 0 && pawnsPerFile[file - 1] > 0;

        const bool hasRightNeighbour =
            file < 7 && pawnsPerFile[file + 1] > 0;

        if (!hasLeftNeighbour && !hasRightNeighbour) {
            score -= ISOLATED_PAWN_PENALTY;
        }

        if (isPassedPawn(square, enemyPawns, color)) {
            score += rank * 10;
        }
    }

    return score;
}


// ============================================================
// PIECE PLACEMENT
// ============================================================

int evaluatePiecePositions(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    int score = 0;

    for (int pieceType = 0; pieceType < 5; ++pieceType) {
        Bitboard pieces = board.pieces[offset + pieceType];

        while (pieces != EMPTY_BB) {
            const int square = std::countr_zero(pieces);
            pieces &= pieces - 1;

            const int relative =
                relativeSquare(square, color);

            switch (pieceType) {
                case 0:
                    score += pawnPositionBonus(relative);
                    break;

                case 1:
                    score += knightPositionBonus(relative);
                    break;

                case 2:
                    score += bishopPositionBonus(relative);
                    break;

                case 3:
                    score += rookPositionBonus(relative);
                    break;

                case 4:
                    score += queenPositionBonus(relative);
                    break;

                default:
                    break;
            }
        }
    }

    return score;
}


// ============================================================
// BISHOP EVALUATION
// ============================================================

int evaluateBishops(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    const Bitboard bishops = board.pieces[offset + 2];
    const Bitboard friendlyPawns = board.pieces[offset];

    const int bishopCount = countBits(bishops);

    int score = 0;

    if (bishopCount >= 2) {
        score += BISHOP_PAIR_BONUS;
    }

    Bitboard bishopCopy = bishops;

    while (bishopCopy != EMPTY_BB) {
        const int bishopSquare =
            std::countr_zero(bishopCopy);

        bishopCopy &= bishopCopy - 1;

        const int bishopColour =
            ((bishopSquare % 8) + (bishopSquare / 8)) % 2;

        Bitboard pawnCopy = friendlyPawns;

        int sameColourPawns = 0;

        while (pawnCopy != EMPTY_BB) {
            const int pawnSquare =
                std::countr_zero(pawnCopy);

            pawnCopy &= pawnCopy - 1;

            const int pawnColour =
                ((pawnSquare % 8) + (pawnSquare / 8)) % 2;

            if (pawnColour == bishopColour) {
                ++sameColourPawns;
            }
        }

        score -= sameColourPawns * BAD_BISHOP_PENALTY;
    }

    return score;
}


// ============================================================
// ROOK EVALUATION
// ============================================================

int evaluateRooks(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    const Bitboard rooks = board.pieces[offset + 3];

    const Bitboard friendlyPawns = board.pieces[offset];

    const Bitboard enemyPawns =
        board.pieces[color == Color::WHITE ? 6 : 0];

    int score = 0;

    Bitboard rookCopy = rooks;

    while (rookCopy != EMPTY_BB) {
        const int rookSquare =
            std::countr_zero(rookCopy);

        rookCopy &= rookCopy - 1;

        const int relative =
            relativeSquare(rookSquare, color);

        const int file = relative % 8;
        const int rank = relative / 8;

        const Bitboard fileMask =
            0x0101010101010101ULL << file;

        const bool hasFriendlyPawn =
            (friendlyPawns & fileMask) != EMPTY_BB;

        const bool hasEnemyPawn =
            (enemyPawns & fileMask) != EMPTY_BB;

        if (!hasFriendlyPawn && !hasEnemyPawn) {
            score += OPEN_FILE_BONUS;
        }
        else if (!hasFriendlyPawn && hasEnemyPawn) {
            score += SEMI_OPEN_FILE_BONUS;
        }

        if (rank == 6) {
            score += ROOK_SEVENTH_RANK_BONUS;
        }
    }

    return score;
}


// ============================================================
// PIECE MOBILITY
// ============================================================

// Counts reachable squares excluding friendly-occupied squares.
// Enemy-occupied squares are retained as potential captures.
int countMobility(
    Bitboard attacks,
    Bitboard friendlyOccupancy
) {
    return countBits(attacks & ~friendlyOccupancy);
}

int evaluateMobility(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    const Bitboard friendlyOccupancy =
        color == Color::WHITE
            ? board.whiteOccupancy
            : board.blackOccupancy;

    int score = 0;

    // Knight mobility.
    Bitboard knights = board.pieces[offset + 1];

    while (knights != EMPTY_BB) {
        const int square = std::countr_zero(knights);
        knights &= knights - 1;

        const Bitboard attacks =
            knightAttacks(static_cast<Square>(square));

        score += countMobility(
            attacks,
            friendlyOccupancy
        ) * KNIGHT_MOBILITY_WEIGHT;
    }

    // Bishop mobility.
    Bitboard bishops = board.pieces[offset + 2];

    while (bishops != EMPTY_BB) {
        const int square = std::countr_zero(bishops);
        bishops &= bishops - 1;

        const Bitboard attacks = bishopAttacks(
            static_cast<Square>(square),
            board.allOccupancy
        );

        score += countMobility(
            attacks,
            friendlyOccupancy
        ) * BISHOP_MOBILITY_WEIGHT;
    }

    // Rook mobility.
    Bitboard rooks = board.pieces[offset + 3];

    while (rooks != EMPTY_BB) {
        const int square = std::countr_zero(rooks);
        rooks &= rooks - 1;

        const Bitboard attacks = rookAttacks(
            static_cast<Square>(square),
            board.allOccupancy
        );

        score += countMobility(
            attacks,
            friendlyOccupancy
        ) * ROOK_MOBILITY_WEIGHT;
    }

    // Queen mobility.
    Bitboard queens = board.pieces[offset + 4];

    while (queens != EMPTY_BB) {
        const int square = std::countr_zero(queens);
        queens &= queens - 1;

        const Bitboard attacks = queenAttacks(
            static_cast<Square>(square),
            board.allOccupancy
        );

        score += countMobility(
            attacks,
            friendlyOccupancy
        ) * QUEEN_MOBILITY_WEIGHT;
    }

    return score;
}


// ============================================================
// KNIGHT OUTPOSTS
// ============================================================

bool isProtectedByFriendlyPawn(
    int square,
    Bitboard friendlyPawns,
    Color color
) {
    while (friendlyPawns != EMPTY_BB) {
        const int pawnSquare =
            std::countr_zero(friendlyPawns);

        friendlyPawns &= friendlyPawns - 1;

        const Bitboard attacks = pawnAttacks(
            color,
            static_cast<Square>(pawnSquare)
        );

        if (getBit(attacks, square)) {
            return true;
        }
    }

    return false;
}

bool canBeChallengedByEnemyPawn(
    int knightSquare,
    Bitboard enemyPawns,
    Color color
) {
    const int knightRelative =
        relativeSquare(knightSquare, color);

    const int knightFile = knightRelative % 8;
    const int knightRank = knightRelative / 8;

    while (enemyPawns != EMPTY_BB) {
        const int pawnSquare =
            std::countr_zero(enemyPawns);

        enemyPawns &= enemyPawns - 1;

        const int relative =
            relativeSquare(pawnSquare, color);

        const int pawnFile = relative % 8;
        const int pawnRank = relative / 8;

        if (std::abs(pawnFile - knightFile) <= 1 &&
            pawnRank > knightRank) {
            return true;
        }
    }

    return false;
}

int evaluateKnightOutposts(
    const Board& board,
    Color color
) {
    const int offset =
        color == Color::WHITE ? 0 : 6;

    Bitboard knights = board.pieces[offset + 1];

    const Bitboard friendlyPawns = board.pieces[offset];

    const Bitboard enemyPawns =
        board.pieces[color == Color::WHITE ? 6 : 0];

    int score = 0;

    while (knights != EMPTY_BB) {
        const int square = std::countr_zero(knights);
        knights &= knights - 1;

        const int relative =
            relativeSquare(square, color);

        const int rank = relative / 8;

        // Require the knight to occupy an advanced square.
        if (rank < 3 || rank > 5) {
            continue;
        }

        const bool protectedByPawn =
            isProtectedByFriendlyPawn(
                square,
                friendlyPawns,
                color
            );

        const bool challengeable =
            canBeChallengedByEnemyPawn(
                square,
                enemyPawns,
                color
            );

        if (protectedByPawn && !challengeable) {
            score += KNIGHT_OUTPOST_BONUS;
        }
    }

    return score;
}


// ============================================================
// KING SAFETY
// ============================================================

int findKingSquare(const Board& board, Color color) {
    const int kingIndex = color == Color::WHITE ? 5 : 11;
    const Bitboard king = board.pieces[kingIndex];

    if (king == EMPTY_BB) {
        return -1;
    }

    return std::countr_zero(king);
}

int evaluatePawnShield(const Board& board, Color color, int kingSquare) {
    const int relativeKing = relativeSquare(kingSquare, color);
    const int kingFile = relativeKing % 8;
    const int kingRank = relativeKing / 8;

    if (kingRank > 1) {
        return 0;
    }

    const Bitboard friendlyPawns =
        board.pieces[color == Color::WHITE ? 0 : 6];
    const int shieldRank = kingRank + 1;
    int score = 0;

    for (int file = kingFile - 1; file <= kingFile + 1; ++file) {
        if (file < 0 || file > 7) {
            continue;
        }

        const int relativeSquareIndex = shieldRank * 8 + file;
        const int actualSquare = color == Color::WHITE
            ? relativeSquareIndex
            : (relativeSquareIndex ^ 56);

        if (getBit(friendlyPawns, actualSquare)) {
            score += PAWN_SHIELD_BONUS;
        }
    }

    return score;
}

int evaluateKingFileExposure(const Board& board, Color color, int kingSquare) {
    const int relativeKing = relativeSquare(kingSquare, color);
    const int kingFile = relativeKing % 8;
    const int kingRank = relativeKing / 8;

    if (kingRank > 2) {
        return 0;
    }

    const Bitboard friendlyPawns =
        board.pieces[color == Color::WHITE ? 0 : 6];
    const Bitboard enemyPawns =
        board.pieces[color == Color::WHITE ? 6 : 0];

    int score = 0;

    for (int file = kingFile - 1; file <= kingFile + 1; ++file) {
        if (file < 0 || file > 7) {
            continue;
        }

        const Bitboard fileMask = 0x0101010101010101ULL << file;
        const bool hasFriendlyPawn = (friendlyPawns & fileMask) != EMPTY_BB;
        const bool hasEnemyPawn = (enemyPawns & fileMask) != EMPTY_BB;

        if (!hasFriendlyPawn && !hasEnemyPawn) {
            score -= OPEN_KING_FILE_PENALTY;
        } else if (!hasFriendlyPawn && hasEnemyPawn) {
            score -= SEMI_OPEN_KING_FILE_PENALTY;
        }
    }

    return score;
}

int evaluateEnemyKingPressure(const Board& board, Color color, int kingSquare) {
    const Color enemyColor =
        color == Color::WHITE ? Color::BLACK : Color::WHITE;
    const int enemyOffset = enemyColor == Color::WHITE ? 0 : 6;

    const Bitboard kingZone =
        kingAttacks(static_cast<Square>(kingSquare)) | (1ULL << kingSquare);

    int pressure = 0;

    auto addPressure = [&pressure, kingZone](Bitboard attacks, int weight) {
        pressure += countBits(attacks & kingZone) * weight;
    };

    Bitboard pieces = board.pieces[enemyOffset];
    while (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        pieces &= pieces - 1;
        addPressure(pawnAttacks(enemyColor, static_cast<Square>(square)),
                    PAWN_KING_PRESSURE_WEIGHT);
    }

    pieces = board.pieces[enemyOffset + 1];
    while (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        pieces &= pieces - 1;
        addPressure(knightAttacks(static_cast<Square>(square)),
                    KNIGHT_KING_PRESSURE_WEIGHT);
    }

    pieces = board.pieces[enemyOffset + 2];
    while (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        pieces &= pieces - 1;
        addPressure(bishopAttacks(static_cast<Square>(square), board.allOccupancy),
                    BISHOP_KING_PRESSURE_WEIGHT);
    }

    pieces = board.pieces[enemyOffset + 3];
    while (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        pieces &= pieces - 1;
        addPressure(rookAttacks(static_cast<Square>(square), board.allOccupancy),
                    ROOK_KING_PRESSURE_WEIGHT);
    }

    pieces = board.pieces[enemyOffset + 4];
    while (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        pieces &= pieces - 1;
        addPressure(queenAttacks(static_cast<Square>(square), board.allOccupancy),
                    QUEEN_KING_PRESSURE_WEIGHT);
    }

    pieces = board.pieces[enemyOffset + 5];
    if (pieces != EMPTY_BB) {
        const int square = std::countr_zero(pieces);
        addPressure(kingAttacks(static_cast<Square>(square)),
                    KING_KING_PRESSURE_WEIGHT);
    }

    return pressure;
}

int evaluateKingPlacement(Color color, int kingSquare) {
    const int relativeKing = relativeSquare(kingSquare, color);
    const int file = relativeKing % 8;
    const int rank = relativeKing / 8;

    // A modest positional bonus for a king on c1/g1 (or c8/g8).
    // This is not proof that castling occurred.
    if (rank == 0 && (file == 2 || file == 6)) {
        return KING_SIDE_PLACEMENT_BONUS;
    }

    return 0;
}

int evaluateKingSafety(const Board& board, Color color) {
    const int kingSquare = findKingSquare(board, color);
    if (kingSquare < 0) {
        return 0;
    }

    return evaluatePawnShield(board, color, kingSquare)
         + evaluateKingFileExposure(board, color, kingSquare)
         - evaluateEnemyKingPressure(board, color, kingSquare)
         + evaluateKingPlacement(color, kingSquare);
}

} // anonymous namespace


// ============================================================
// MATERIAL EVALUATION
// ============================================================

int evaluateMaterial(const Position& position) {
    const Board& board = position.board;

    int whiteScore = 0;
    int blackScore = 0;

    whiteScore += countBits(board.pieces[0]) * PAWN_VALUE;
    whiteScore += countBits(board.pieces[1]) * KNIGHT_VALUE;
    whiteScore += countBits(board.pieces[2]) * BISHOP_VALUE;
    whiteScore += countBits(board.pieces[3]) * ROOK_VALUE;
    whiteScore += countBits(board.pieces[4]) * QUEEN_VALUE;

    blackScore += countBits(board.pieces[6]) * PAWN_VALUE;
    blackScore += countBits(board.pieces[7]) * KNIGHT_VALUE;
    blackScore += countBits(board.pieces[8]) * BISHOP_VALUE;
    blackScore += countBits(board.pieces[9]) * ROOK_VALUE;
    blackScore += countBits(board.pieces[10]) * QUEEN_VALUE;

    return whiteScore - blackScore;
}


// ============================================================
// COMPLETE POSITION EVALUATION
// ============================================================

int evaluatePosition(const Position& position) {
    const Board& board = position.board;

    const int materialScore =
        evaluateMaterial(position);

    const int whiteScore =
        evaluatePiecePositions(board, Color::WHITE) +
        evaluatePawnStructure(board, Color::WHITE) +
        evaluateBishops(board, Color::WHITE) +
        evaluateRooks(board, Color::WHITE) +
        evaluateMobility(board, Color::WHITE) +
        evaluateKnightOutposts(board, Color::WHITE) +
        evaluateKingSafety(board, Color::WHITE);

    const int blackScore =
        evaluatePiecePositions(board, Color::BLACK) +
        evaluatePawnStructure(board, Color::BLACK) +
        evaluateBishops(board, Color::BLACK) +
        evaluateRooks(board, Color::BLACK) +
        evaluateMobility(board, Color::BLACK) +
        evaluateKnightOutposts(board, Color::BLACK) +
        evaluateKingSafety(board, Color::BLACK);

    return materialScore + whiteScore - blackScore;
}

}
