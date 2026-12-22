
#include "core/makemove.hpp"
#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>

using namespace knightfall;

// ------------------------------------------------------------
// Helper Functions
// ------------------------------------------------------------

void addTestPiece(Position& position, Piece piece, int square) {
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

bool samePosition(const Position& a, const Position& b) {
    return a.board.pieces == b.board.pieces &&
           a.board.whiteOccupancy == b.board.whiteOccupancy &&
           a.board.blackOccupancy == b.board.blackOccupancy &&
           a.board.allOccupancy == b.board.allOccupancy &&
           a.sideToMove == b.sideToMove &&
           a.castlingRights == b.castlingRights &&
           a.enPassantSquare == b.enPassantSquare &&
           a.halfmoveClock == b.halfmoveClock &&
           a.fullmoveNumber == b.fullmoveNumber &&
           a.zobristHash == b.zobristHash;
}

void testMakeUnmake(
    Position& position,
    const Move& move
) {
    const Position original = position;

    UndoInfo undo;

    makeMove(position, move, undo);
    unmakeMove(position, move, undo);

    assert(samePosition(position, original));
}

// ------------------------------------------------------------
// Test 1: Quiet Move
// ------------------------------------------------------------

void testQuietMove() {
    Position position;
    position.setStartingPosition();

    Move move{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::QUIET
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(!getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 12));
    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 28));
    assert(position.sideToMove == Color::BLACK);

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 12));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 28));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 2: Capture
// ------------------------------------------------------------

void testCapture() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::B_KING, 60);
    addTestPiece(position, Piece::W_ROOK, 0);
    addTestPiece(position, Piece::B_KNIGHT, 8);

    position.board.updateOccupancy();

    Move move{
        Square::A1,
        Square::A2,
        PieceType::QUEEN,
        MoveFlag::CAPTURE
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 8));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::B_KNIGHT)], 8));

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 0));
    assert(getBit(position.board.pieces[pieceIndex(Piece::B_KNIGHT)], 8));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 3: Double Pawn Push
// ------------------------------------------------------------

void testDoublePawnPush() {
    Position position;
    position.setStartingPosition();

    Move move{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::DOUBLE_PAWN_PUSH
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(position.enPassantSquare == squareIndex(Square::E3));
    assert(position.sideToMove == Color::BLACK);

    unmakeMove(position, move, undo);

    assert(position.enPassantSquare == -1);
    assert(position.sideToMove == Color::WHITE);

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 4: En Passant
// ------------------------------------------------------------

void testEnPassant() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::B_KING, 60);
    addTestPiece(position, Piece::W_PAWN, 36);
    addTestPiece(position, Piece::B_PAWN, 35);

    position.enPassantSquare = squareIndex(Square::D6);
    position.board.updateOccupancy();

    Move move{
        Square::E5,
        Square::D6,
        PieceType::QUEEN,
        MoveFlag::EN_PASSANT
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 43));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::B_PAWN)], 35));
    assert(position.enPassantSquare == -1);

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 36));
    assert(getBit(position.board.pieces[pieceIndex(Piece::B_PAWN)], 35));
    assert(position.enPassantSquare == squareIndex(Square::D6));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 5: Promotion
// ------------------------------------------------------------

void testPromotion() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::B_KING, 60);
    addTestPiece(position, Piece::W_PAWN, 48);

    position.board.updateOccupancy();

    Move move{
        Square::A7,
        Square::A8,
        PieceType::QUEEN,
        MoveFlag::PROMOTION
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_QUEEN)], 56));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 48));

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 48));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::W_QUEEN)], 56));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 6: Promotion Capture
// ------------------------------------------------------------

void testPromotionCapture() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::B_KING, 60);
    addTestPiece(position, Piece::W_PAWN, 54);
    addTestPiece(position, Piece::B_ROOK, 63);

    position.board.updateOccupancy();

    Move move{
        Square::G7,
        Square::H8,
        PieceType::QUEEN,
        MoveFlag::PROMOTION_CAPTURE
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_QUEEN)], 63));
    assert(!getBit(position.board.pieces[pieceIndex(Piece::B_ROOK)], 63));

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 54));
    assert(getBit(position.board.pieces[pieceIndex(Piece::B_ROOK)], 63));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 7: Kingside Castling
// ------------------------------------------------------------

void testKingSideCastling() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::W_ROOK, 7);
    addTestPiece(position, Piece::B_KING, 60);

    position.castlingRights = WHITE_KING_SIDE;
    position.board.updateOccupancy();

    Move move{
        Square::E1,
        Square::G1,
        PieceType::QUEEN,
        MoveFlag::KING_CASTLE
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_KING)], 6));
    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 5));
    assert(position.castlingRights == 0);

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_KING)], 4));
    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 7));
    assert(position.castlingRights == WHITE_KING_SIDE);

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 8: Queenside Castling
// ------------------------------------------------------------

void testQueenSideCastling() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::W_ROOK, 0);
    addTestPiece(position, Piece::B_KING, 60);

    position.castlingRights = WHITE_QUEEN_SIDE;
    position.board.updateOccupancy();

    Move move{
        Square::E1,
        Square::C1,
        PieceType::QUEEN,
        MoveFlag::QUEEN_CASTLE
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_KING)], 2));
    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 3));
    assert(position.castlingRights == 0);

    unmakeMove(position, move, undo);

    assert(getBit(position.board.pieces[pieceIndex(Piece::W_KING)], 4));
    assert(getBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 0));
    assert(position.castlingRights == WHITE_QUEEN_SIDE);

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 9: Castling Rights After Rook Movement
// ------------------------------------------------------------

void testCastlingRightsAfterRookMove() {
    Position position;
    setupEmptyPosition(position);

    addTestPiece(position, Piece::W_KING, 4);
    addTestPiece(position, Piece::W_ROOK, 7);
    addTestPiece(position, Piece::B_KING, 60);

    position.castlingRights = WHITE_KING_SIDE;
    position.board.updateOccupancy();

    Move move{
        Square::H1,
        Square::H2,
        PieceType::QUEEN,
        MoveFlag::QUIET
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(!position.hasCastlingRight(WHITE_KING_SIDE));

    unmakeMove(position, move, undo);

    assert(position.hasCastlingRight(WHITE_KING_SIDE));

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Test 10: Fullmove and Halfmove Clocks
// ------------------------------------------------------------

void testMoveClocks() {
    Position position;
    position.setStartingPosition();

    position.fullmoveNumber = 5;
    position.halfmoveClock = 12;

    Move move{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::DOUBLE_PAWN_PUSH
    };

    UndoInfo undo;

    makeMove(position, move, undo);

    assert(position.halfmoveClock == 0);
    assert(position.fullmoveNumber == 5);

    unmakeMove(position, move, undo);

    assert(position.halfmoveClock == 12);
    assert(position.fullmoveNumber == 5);

    testMakeUnmake(position, move);
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int main() {
    testQuietMove();
    testCapture();
    testDoublePawnPush();
    testEnPassant();
    testPromotion();
    testPromotionCapture();
    testKingSideCastling();
    testQueenSideCastling();
    testCastlingRightsAfterRookMove();
    testMoveClocks();

    std::cout << "All make/unmake move tests passed!\n";

    return 0;
}

