
#include "core/movegen.hpp"
#include "core/makemove.hpp"
#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>

using namespace knightfall;

void addPiece(Position& position, Piece piece, int square) {
    setBit(position.board.pieces[pieceIndex(piece)], square);
}

void setupEmptyPosition(Position& position) {
    position.board.clear();
    position.sideToMove = Color::WHITE;
    position.castlingRights = 0;
    position.enPassantSquare = -1;
    position.halfmoveClock = 0;
    position.fullmoveNumber = 1;
}

bool containsMove(
    const std::vector<Move>& moves,
    Square from,
    Square to
) {
    for (const Move& move : moves) {
        if (move.from == from && move.to == to) {
            return true;
        }
    }

    return false;
}

// Test 1: Starting position must have 20 legal moves.
void testStartingPosition() {
    Position position;
    position.setStartingPosition();

    const auto moves = generateLegalMoves(position);

    assert(moves.size() == 20);
}

// Test 2: A pinned rook cannot expose its king.
void testPinnedPiece() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);  // E1
    addPiece(position, Piece::W_ROOK, 12); // E2
    addPiece(position, Piece::B_ROOK, 60); // E8
    addPiece(position, Piece::B_KING, 56); // A8

    position.board.updateOccupancy();

    const auto moves = generateLegalMoves(position);

    // The rook cannot move sideways and expose the king.
    assert(!containsMove(moves, Square::E2, Square::D2));
    assert(!containsMove(moves, Square::E2, Square::F2));

    // The rook can still move along the pinning file.
    assert(containsMove(moves, Square::E2, Square::E3));
}

// Test 3: The king cannot move into an attacked square.
void testKingCannotMoveIntoCheck() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);  // E1
    addPiece(position, Piece::B_KING, 56); // A8
    addPiece(position, Piece::B_ROOK, 60); // E8

    position.board.updateOccupancy();

    const auto moves = generateLegalMoves(position);

    // E2 is attacked by the black rook.
    assert(!containsMove(moves, Square::E1, Square::E2));
}

// Test 4: A king can escape check to a safe square.
void testKingEscapesCheck() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);  // E1
    addPiece(position, Piece::B_KING, 56); // A8
    addPiece(position, Piece::B_ROOK, 60); // E8

    position.board.updateOccupancy();

    assert(isKingInCheck(position, Color::WHITE));

    const auto moves = generateLegalMoves(position);

    // D1 is not attacked by the rook or black king.
    assert(containsMove(moves, Square::E1, Square::D1));
}

// Test 5: Checkmate has no legal moves.
void testCheckmate() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 0);  // A1
    addPiece(position, Piece::B_KING, 18); // C3
    addPiece(position, Piece::B_QUEEN, 9); // B2

    position.board.updateOccupancy();

    assert(isKingInCheck(position, Color::WHITE));

    const auto moves = generateLegalMoves(position);

    assert(moves.empty());
}

int main() {
    testStartingPosition();
    testPinnedPiece();
    testKingCannotMoveIntoCheck();
    testKingEscapesCheck();
    testCheckmate();

    std::cout << "All legal move tests passed!\n";

    return 0;
}
