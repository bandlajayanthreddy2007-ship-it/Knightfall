
#include "core/draw.hpp"
#include "core/movegen.hpp"
#include "core/bitboard.hpp"

#include <algorithm>
#include <cassert>

namespace knightfall {

// ============================================================
// Repetition History
// ============================================================

void RepetitionHistory::push(std::uint64_t hash) {
    hashes.push_back(hash);
}

void RepetitionHistory::pop() {
    assert(!hashes.empty());
    hashes.pop_back();
}

std::size_t RepetitionHistory::currentPositionOccurrences() const {
    if (hashes.empty()) {
        return 0;
    }

    const std::uint64_t currentHash = hashes.back();

    return static_cast<std::size_t>(
        std::count(hashes.begin(), hashes.end(), currentHash)
    );
}

bool RepetitionHistory::isThreefoldRepetition() const {
    return currentPositionOccurrences() >= 3;
}

std::size_t RepetitionHistory::size() const {
    return hashes.size();
}

void RepetitionHistory::clear() {
    hashes.clear();
}

// ============================================================
// Move-Count Draw Rules
// ============================================================

bool isFiftyMoveRuleDraw(const Position& position) {
    return position.halfmoveClock >= 100;
}

bool isSeventyFiveMoveRuleDraw(const Position& position) {
    return position.halfmoveClock >= 150;
}

// ============================================================
// Threefold Repetition
// ============================================================

bool isThreefoldRepetitionDraw(const RepetitionHistory& history) {
    return history.isThreefoldRepetition();
}

// ============================================================
// Stalemate
// ============================================================

bool isStalemate(const Position& position) {

    // A checked king cannot be stalemated.
    if (isKingInCheck(position, position.sideToMove)) {
        return false;
    }

    // Generate legal moves on a copy.
    Position positionCopy = position;

    return generateLegalMoves(positionCopy).empty();
}

// ============================================================
// Insufficient Material
// ============================================================

bool isInsufficientMaterial(const Position& position) {

    const Board& board = position.board;

    // Piece indices:
    // 0 = White Pawn
    // 1 = White Knight
    // 2 = White Bishop
    // 3 = White Rook
    // 4 = White Queen
    // 5 = White King
    // 6 = Black Pawn
    // 7 = Black Knight
    // 8 = Black Bishop
    // 9 = Black Rook
    // 10 = Black Queen
    // 11 = Black King

    // Any pawn, rook or queen means sufficient material.
    if (board.pieces[0] ||
        board.pieces[3] ||
        board.pieces[4] ||
        board.pieces[6] ||
        board.pieces[9] ||
        board.pieces[10]) {

        return false;
    }

    const int whiteKnights = countBits(board.pieces[1]);
    const int whiteBishops = countBits(board.pieces[2]);

    const int blackKnights = countBits(board.pieces[7]);
    const int blackBishops = countBits(board.pieces[8]);

    const int totalKnights = whiteKnights + blackKnights;
    const int totalBishops = whiteBishops + blackBishops;

    const int totalMinorPieces = totalKnights + totalBishops;

    // King versus king.
    if (totalMinorPieces == 0) {
        return true;
    }

    // King and one bishop or knight versus king.
    if (totalMinorPieces == 1) {
        return true;
    }

    // Bishop versus bishop on same-coloured squares.
    if (totalKnights == 0 && totalBishops == 2) {

        Bitboard bishops =
            board.pieces[2] | board.pieces[8];

        const int square1 = popLSB(bishops);
        const int square2 = popLSB(bishops);

        const bool colour1 =
            ((square1 / 8 + square1 % 8) % 2) == 0;

        const bool colour2 =
            ((square2 / 8 + square2 % 8) % 2) == 0;

        return colour1 == colour2;
    }

    return false;
}

}

