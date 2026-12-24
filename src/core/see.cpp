#include "core/see.hpp"

#include "core/attacks.hpp"
#include "core/bitboard.hpp"

#include <algorithm>
#include <array>
#include <bit>

namespace knightfall {
namespace {

constexpr std::array<int, 6> PIECE_VALUES = {
    100, 300, 320, 500, 900, 20'000
};

constexpr int colorOffset(Color color) {
    return color == Color::WHITE ? 0 : 6;
}

constexpr Color opposite(Color color) {
    return color == Color::WHITE ? Color::BLACK : Color::WHITE;
}

int pieceTypeValue(PieceType type) {
    return PIECE_VALUES[static_cast<int>(type)];
}

int findPieceTypeAt(
    const std::array<Bitboard, 12>& pieces,
    Color color,
    int square
) {
    const int offset = colorOffset(color);

    for (int type = 0; type < 6; ++type) {
        if (getBit(pieces[offset + type], square)) {
            return type;
        }
    }

    return -1;
}

Bitboard attackersTo(
    int target,
    Color byColor,
    const std::array<Bitboard, 12>& pieces,
    Bitboard occupancy
) {
    const Square targetSquare = static_cast<Square>(target);
    const int offset = colorOffset(byColor);

    const Bitboard pawns =
        pawnAttacks(opposite(byColor), targetSquare) & pieces[offset];

    const Bitboard knights =
        knightAttacks(targetSquare) & pieces[offset + 1];

    const Bitboard bishopsQueens =
        (bishopAttacks(targetSquare, occupancy) &
         (pieces[offset + 2] | pieces[offset + 4]));

    const Bitboard rooksQueens =
        (rookAttacks(targetSquare, occupancy) &
         (pieces[offset + 3] | pieces[offset + 4]));

    const Bitboard kings =
        kingAttacks(targetSquare) & pieces[offset + 5];

    return pawns | knights | bishopsQueens | rooksQueens | kings;
}

bool removeLeastValuableAttacker(
    int target,
    Color color,
    std::array<Bitboard, 12>& pieces,
    Bitboard& occupancy,
    int& attackerType,
    int& attackerSquare
) {
    const Bitboard attackers =
        attackersTo(target, color, pieces, occupancy);

    const int offset = colorOffset(color);

    for (int type = 0; type < 6; ++type) {
        Bitboard candidates = attackers & pieces[offset + type];

        if (candidates != EMPTY_BB) {
            attackerType = type;
            attackerSquare = popLSB(candidates);
            return true;
        }
    }

    return false;
}

} // namespace

int staticExchangeEvaluation(
    const Position& position,
    const Move& move
) {
    if (!move.isCapture()) {
        return 0;
    }

    const Color movingColor = position.sideToMove;
    const Color enemyColor = opposite(movingColor);

    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    std::array<Bitboard, 12> pieces = position.board.pieces;
    Bitboard occupancy = position.board.allOccupancy;

    const int movingType =
        findPieceTypeAt(pieces, movingColor, from);

    if (movingType < 0) {
        return 0;
    }

    int capturedSquare = to;
    int capturedType = findPieceTypeAt(pieces, enemyColor, capturedSquare);

    if (move.flag == MoveFlag::EN_PASSANT) {
        capturedSquare += movingColor == Color::WHITE ? -8 : 8;
        capturedType = findPieceTypeAt(
            pieces,
            enemyColor,
            capturedSquare
        );
    }

    if (capturedType < 0 || capturedType == 5) {
        return 0;
    }

    int initialGain = pieceTypeValue(
        static_cast<PieceType>(capturedType)
    );

    int placedType = movingType;

    if (move.isPromotion()) {
        placedType = static_cast<int>(move.promotion);
        initialGain +=
            pieceTypeValue(move.promotion) -
            pieceTypeValue(PieceType::PAWN);
    }

    // Apply the initial capture to the local exchange position.
    pieces[colorOffset(movingColor) + movingType] &=
        ~squareBB(from);
    pieces[colorOffset(enemyColor) + capturedType] &=
        ~squareBB(capturedSquare);
    occupancy &= ~squareBB(from);
    occupancy &= ~squareBB(capturedSquare);

    pieces[colorOffset(movingColor) + placedType] |= squareBB(to);
    occupancy |= squareBB(to);

    std::array<int, 32> gains{};
    gains[0] = initialGain;

    int depth = 0;
    int occupantType = placedType;
    Color side = enemyColor;

    while (depth + 1 < static_cast<int>(gains.size())) {
        int attackerType = -1;
        int attackerSquare = -1;

        if (!removeLeastValuableAttacker(
                to,
                side,
                pieces,
                occupancy,
                attackerType,
                attackerSquare)) {
            break;
        }

        ++depth;
        const int previousOccupantType = occupantType;
        gains[depth] =
            pieceTypeValue(static_cast<PieceType>(previousOccupantType)) -
            gains[depth - 1];

        // Remove the current occupant and move the selected attacker
        // onto the exchange square.
        pieces[colorOffset(opposite(side)) + previousOccupantType] &=
            ~squareBB(to);
        pieces[colorOffset(side) + attackerType] &=
            ~squareBB(attackerSquare);
        occupancy &= ~squareBB(attackerSquare);

        occupantType = attackerType;
        pieces[colorOffset(side) + occupantType] |= squareBB(to);

        // A king may not capture onto a square attacked by the opponent.
        // This handles king recaptures while retaining the documented
        // pseudo-legal approximation for pinned non-king attackers.
        if (attackerType == static_cast<int>(PieceType::KING) &&
            attackersTo(to, opposite(side), pieces, occupancy) != EMPTY_BB) {
            pieces[colorOffset(side) + occupantType] &= ~squareBB(to);
            pieces[colorOffset(side) + attackerType] |=
                squareBB(attackerSquare);
            occupancy |= squareBB(attackerSquare);
            pieces[colorOffset(opposite(side)) + previousOccupantType] |=
                squareBB(to);
            --depth;
            break;
        }

        side = opposite(side);
    }

    // Both players may decline an unfavourable continuation.
    while (depth > 0) {
        gains[depth - 1] =
            -std::max(-gains[depth - 1], gains[depth]);
        --depth;
    }

    return gains[0];
}

} // namespace knightfall
