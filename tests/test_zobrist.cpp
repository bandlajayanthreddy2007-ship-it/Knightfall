
#include "core/zobrist.hpp"
#include "core/position.hpp"
#include "core/makemove.hpp"
#include "core/bitboard.hpp"

#include <cstdlib>
#include <iostream>

using namespace knightfall;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition             \
                      << " at line " << __LINE__ << '\n';     \
            std::exit(EXIT_FAILURE);                          \
        }                                                     \
    } while (false)

// ------------------------------------------------------------
// Helpers
// ------------------------------------------------------------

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

void finalizePosition(Position& position) {
    position.board.updateOccupancy();
    position.zobristHash = computeZobristHash(position);
}

void verifyIncrementalHash(Position& position, const Move& move) {
    const Position original = position;

    UndoInfo undo;

    // Verify hash after making the move.
    makeMove(position, move, undo);

    CHECK(position.zobristHash == computeZobristHash(position));

    // Verify hash after unmaking the move.
    unmakeMove(position, move, undo);

    CHECK(position.zobristHash == computeZobristHash(position));
    CHECK(position.zobristHash == original.zobristHash);

    CHECK(position.board.pieces == original.board.pieces);
    CHECK(position.sideToMove == original.sideToMove);
    CHECK(position.castlingRights == original.castlingRights);
    CHECK(position.enPassantSquare == original.enPassantSquare);
}

// ------------------------------------------------------------
// Original Full-Hash Tests
// ------------------------------------------------------------

void testDeterministicHash() {
    Position position;
    position.setStartingPosition();

    CHECK(computeZobristHash(position) ==
          computeZobristHash(position));

    std::cout << "[PASS] Deterministic hashing\n";
}

void testPieceSquareHashing() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p2.board.pieces[0] &= ~squareBB(12);
    p2.board.pieces[0] |= squareBB(20);
    p2.board.updateOccupancy();

    CHECK(computeZobristHash(p1) != computeZobristHash(p2));

    std::cout << "[PASS] Piece-square hashing\n";
}

void testSideToMoveHashing() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;
    p2.sideToMove = Color::BLACK;

    CHECK(computeZobristHash(p1) != computeZobristHash(p2));

    std::cout << "[PASS] Side-to-move hashing\n";
}

void testCastlingHashing() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;
    p2.clearCastlingRight(WHITE_KING_SIDE);

    CHECK(computeZobristHash(p1) != computeZobristHash(p2));

    std::cout << "[PASS] Castling-right hashing\n";
}

void testEnPassantHashing() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;
    p2.enPassantSquare = 20;

    CHECK(computeZobristHash(p1) != computeZobristHash(p2));

    std::cout << "[PASS] En-passant hashing\n";
}

void testSameEnPassantFile() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p1.enPassantSquare = 20;
    p2.enPassantSquare = 44;

    CHECK(computeZobristHash(p1) == computeZobristHash(p2));

    std::cout << "[PASS] En-passant file representation\n";
}

void testDifferentCastlingConfigurations() {
    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;
    p2.castlingRights = 0;

    CHECK(computeZobristHash(p1) != computeZobristHash(p2));

    std::cout << "[PASS] Different castling configurations\n";
}

// ------------------------------------------------------------
// Incremental Hash Tests
// ------------------------------------------------------------

void testIncrementalQuietMove() {
    Position position;
    position.setStartingPosition();

    Move move{
        Square::G1, Square::F3,
        PieceType::QUEEN, MoveFlag::QUIET
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental quiet move\n";
}

void testIncrementalCapture() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::B_KING, 60);
    addPiece(position, Piece::W_ROOK, 0);
    addPiece(position, Piece::B_KNIGHT, 8);

    finalizePosition(position);

    Move move{
        Square::A1, Square::A2,
        PieceType::QUEEN, MoveFlag::CAPTURE
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental capture\n";
}

void testIncrementalDoublePawnPush() {
    Position position;
    position.setStartingPosition();

    Move move{
        Square::E2, Square::E4,
        PieceType::QUEEN, MoveFlag::DOUBLE_PAWN_PUSH
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental double pawn push\n";
}

void testIncrementalEnPassant() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::B_KING, 60);
    addPiece(position, Piece::W_PAWN, 36);
    addPiece(position, Piece::B_PAWN, 35);

    position.enPassantSquare = squareIndex(Square::D6);

    finalizePosition(position);

    Move move{
        Square::E5, Square::D6,
        PieceType::QUEEN, MoveFlag::EN_PASSANT
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental en passant\n";
}

void testIncrementalPromotion() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::B_KING, 60);
    addPiece(position, Piece::W_PAWN, 48);

    finalizePosition(position);

    Move move{
        Square::A7, Square::A8,
        PieceType::QUEEN, MoveFlag::PROMOTION
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental promotion\n";
}

void testIncrementalPromotionCapture() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::B_KING, 60);
    addPiece(position, Piece::W_PAWN, 54);
    addPiece(position, Piece::B_ROOK, 63);

    finalizePosition(position);

    Move move{
        Square::G7, Square::H8,
        PieceType::QUEEN, MoveFlag::PROMOTION_CAPTURE
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental promotion capture\n";
}

void testIncrementalCastling() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::W_ROOK, 7);
    addPiece(position, Piece::B_KING, 60);

    position.castlingRights = WHITE_KING_SIDE;

    finalizePosition(position);

    Move move{
        Square::E1, Square::G1,
        PieceType::QUEEN, MoveFlag::KING_CASTLE
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Incremental castling\n";
}

// Both the old en-passant contribution and old castling
// contribution must be removed during the same move.
void testSimultaneousEnPassantAndCastlingChanges() {
    Position position;
    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::W_ROOK, 7);
    addPiece(position, Piece::B_KING, 60);
    addPiece(position, Piece::B_PAWN, 35);

    position.castlingRights = WHITE_KING_SIDE;
    position.enPassantSquare = squareIndex(Square::D6);

    finalizePosition(position);

    Move move{
        Square::E1, Square::F1,
        PieceType::QUEEN, MoveFlag::QUIET
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Simultaneous en-passant and castling updates\n";
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int main() {
    std::cout << "\nKnightfall Zobrist Tests\n\n";

    testDeterministicHash();
    testPieceSquareHashing();
    testSideToMoveHashing();
    testCastlingHashing();
    testEnPassantHashing();
    testSameEnPassantFile();
    testDifferentCastlingConfigurations();

    testIncrementalQuietMove();
    testIncrementalCapture();
    testIncrementalDoublePawnPush();
    testIncrementalEnPassant();
    testIncrementalPromotion();
    testIncrementalPromotionCapture();
    testIncrementalCastling();
    testSimultaneousEnPassantAndCastlingChanges();

    std::cout << "\nAll Knightfall Zobrist tests passed!\n";

    return EXIT_SUCCESS;
}

