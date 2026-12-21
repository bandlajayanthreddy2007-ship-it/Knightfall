
#include "core/fen.hpp"
#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace knightfall;

// ============================================================
// Test 1: Starting Position
// ============================================================

void testStartingPositionFEN() {
    Position position;

    const std::string fen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    assert(parseFEN(fen, position));
    assert(toFEN(position) == fen);

    assert(countBits(position.board.whiteOccupancy) == 16);
    assert(countBits(position.board.blackOccupancy) == 16);
}

// ============================================================
// Test 2: Black to Move
// ============================================================

void testBlackToMove() {
    Position position;

    const std::string fen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1";

    assert(parseFEN(fen, position));
    assert(position.sideToMove == Color::BLACK);
    assert(toFEN(position) == fen);
}

// ============================================================
// Test 3: Castling Rights
// ============================================================

void testCastlingRights() {
    Position position;

    const std::string fen =
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1";

    assert(parseFEN(fen, position));

    assert(position.hasCastlingRight(WHITE_KING_SIDE));
    assert(position.hasCastlingRight(WHITE_QUEEN_SIDE));
    assert(position.hasCastlingRight(BLACK_KING_SIDE));
    assert(position.hasCastlingRight(BLACK_QUEEN_SIDE));

    assert(toFEN(position) == fen);
}

// ============================================================
// Test 4: En Passant Square
// ============================================================

void testEnPassantSquare() {
    Position position;

    const std::string fen =
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";

    assert(parseFEN(fen, position));

    assert(position.enPassantSquare == squareIndex(Square::E3));
    assert(toFEN(position) == fen);
}

// ============================================================
// Test 5: Move Counters
// ============================================================

void testMoveCounters() {
    Position position;

    // Both kings are on the board and not adjacent.
    const std::string fen =
        "4k3/8/8/8/8/8/8/4K3 w - - 17 42";

    assert(parseFEN(fen, position));

    assert(position.halfmoveClock == 17);
    assert(position.fullmoveNumber == 42);

    assert(toFEN(position) == fen);
}

// ============================================================
// Test 6: Invalid FEN Syntax
// ============================================================

void testInvalidFEN() {
    Position position;
    position.setStartingPosition();

    const std::string original = toFEN(position);

    // Invalid number of fields.
    assert(!parseFEN("invalid fen", position));

    // Invalid active color.
    assert(!parseFEN(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1",
        position));

    // Duplicate castling rights.
    assert(!parseFEN(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KK - 0 1",
        position));

    // Negative halfmove clock.
    assert(!parseFEN(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - -1 1",
        position));

    // Invalid en passant square.
    assert(!parseFEN(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq z9 0 1",
        position));

    // Invalid board layout: rank contains too many squares.
    assert(!parseFEN(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPPP/RNBQKBNR w KQkq - 0 1",
        position));

    // Failed parsing must preserve the previous position.
    assert(toFEN(position) == original);
}

// ============================================================
// Main
// ============================================================

int main() {
    testStartingPositionFEN();
    testBlackToMove();
    testCastlingRights();
    testEnPassantSquare();
    testMoveCounters();
    testInvalidFEN();

    std::cout << "All FEN tests passed!\n";

    return 0;
}
