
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


// ============================================================
// HELPERS
// ============================================================

void addPiece(Position& position, Piece piece, int square) {

    setBit(
        position.board.pieces[pieceIndex(piece)],
        square
    );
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

    position.zobristHash =
        computeZobristHash(position);
}


void verifyIncrementalHash(
    Position& position,
    const Move& move
) {

    const Position original = position;

    UndoInfo undo;

    // Verify hash after making the move.
    makeMove(position, move, undo);

    CHECK(
        position.zobristHash ==
        computeZobristHash(position)
    );

    // Verify hash after unmaking the move.
    unmakeMove(position, move, undo);

    CHECK(
        position.zobristHash ==
        computeZobristHash(position)
    );

    CHECK(position.zobristHash == original.zobristHash);

    CHECK(position.board.pieces == original.board.pieces);

    CHECK(position.sideToMove == original.sideToMove);

    CHECK(position.castlingRights == original.castlingRights);

    CHECK(position.enPassantSquare == original.enPassantSquare);
}


// ============================================================
// FULL HASH TESTS
// ============================================================

void testDeterministicHash() {

    Position position;
    position.setStartingPosition();

    CHECK(
        computeZobristHash(position) ==
        computeZobristHash(position)
    );

    std::cout << "[PASS] Deterministic hashing\n";
}


void testPieceSquareHashing() {

    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p2.board.pieces[0] &= ~squareBB(12);
    p2.board.pieces[0] |= squareBB(20);

    p2.board.updateOccupancy();

    CHECK(
        computeZobristHash(p1) !=
        computeZobristHash(p2)
    );

    std::cout << "[PASS] Piece-square hashing\n";
}


void testSideToMoveHashing() {

    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p2.sideToMove = Color::BLACK;

    CHECK(
        computeZobristHash(p1) !=
        computeZobristHash(p2)
    );

    std::cout << "[PASS] Side-to-move hashing\n";
}


void testCastlingHashing() {

    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p2.clearCastlingRight(WHITE_KING_SIDE);

    CHECK(
        computeZobristHash(p1) !=
        computeZobristHash(p2)
    );

    std::cout << "[PASS] Castling-right hashing\n";
}


// ============================================================
// EN-PASSANT HASH TESTS
// ============================================================

// No adjacent pawn can capture en passant.
// Therefore, the EP target must not affect the hash.

void testEnPassantIgnoredWithoutCapturer() {

    Position p1;

    setupEmptyPosition(p1);

    addPiece(p1, Piece::W_KING, 4);
    addPiece(p1, Piece::B_KING, 60);

    // Black pawn on d5, but no white pawn on c5/e5.
    addPiece(p1, Piece::B_PAWN, 35);

    finalizePosition(p1);

    Position p2 = p1;

    p2.enPassantSquare = squareIndex(Square::D6);

    p2.zobristHash = computeZobristHash(p2);

    CHECK(
        !hasLegalEnPassantCapture(p2)
    );

    CHECK(
        computeZobristHash(p1) ==
        computeZobristHash(p2)
    );

    std::cout << "[PASS] En-passant ignored without capturer\n";
}


// A legal en-passant capture exists.
// Therefore, the EP file must affect the hash.

void testEnPassantHashing() {

    Position p1;

    setupEmptyPosition(p1);

    addPiece(p1, Piece::W_KING, 4);
    addPiece(p1, Piece::B_KING, 60);

    // White pawn on e5.
    addPiece(p1, Piece::W_PAWN, 36);

    // Black pawn on d5.
    addPiece(p1, Piece::B_PAWN, 35);

    finalizePosition(p1);

    Position p2 = p1;

    p2.enPassantSquare = squareIndex(Square::D6);

    p2.zobristHash = computeZobristHash(p2);

    CHECK(
        hasLegalEnPassantCapture(p2)
    );

    CHECK(
        computeZobristHash(p1) !=
        computeZobristHash(p2)
    );

    // Verify that the d-file EP key is used.
    CHECK(
        (computeZobristHash(p1) ^
         computeZobristHash(p2))
        ==
        zobristEnPassantKey(3)
    );

    std::cout << "[PASS] Legal en-passant hashing\n";
}


// En-passant is pseudo-legal but exposes the king.
// Therefore, it must not affect the hash.

void testEnPassantIgnoredWhenPinned() {

    Position p1;

    setupEmptyPosition(p1);

    // White king on e1.
    addPiece(p1, Piece::W_KING, 4);

    // Black king on a8.
    addPiece(p1, Piece::B_KING, 56);

    // Black rook on e8.
    addPiece(p1, Piece::B_ROOK, 60);

    // White pawn on e5 blocks the rook.
    addPiece(p1, Piece::W_PAWN, 36);

    // Black pawn on d5.
    addPiece(p1, Piece::B_PAWN, 35);

    finalizePosition(p1);

    Position p2 = p1;

    p2.enPassantSquare = squareIndex(Square::D6);

    p2.zobristHash = computeZobristHash(p2);

    CHECK(
        !hasLegalEnPassantCapture(p2)
    );

    CHECK(
        computeZobristHash(p1) ==
        computeZobristHash(p2)
    );

    std::cout << "[PASS] Illegal pinned en-passant ignored\n";
}


// Verify that EP hashing uses the file key,
// not the complete target-square key.

void testEnPassantFileRepresentation() {

    Position p1;

    setupEmptyPosition(p1);

    addPiece(p1, Piece::W_KING, 4);
    addPiece(p1, Piece::B_KING, 60);

    addPiece(p1, Piece::W_PAWN, 36);
    addPiece(p1, Piece::B_PAWN, 35);

    finalizePosition(p1);

    Position p2 = p1;

    p2.enPassantSquare = squareIndex(Square::D6);

    const ZobristKey hashWithoutEP =
        computeZobristHash(p1);

    const ZobristKey hashWithEP =
        computeZobristHash(p2);

    CHECK(
        (hashWithoutEP ^ hashWithEP) ==
        zobristEnPassantKey(3)
    );

    std::cout << "[PASS] En-passant file representation\n";
}


void testDifferentCastlingConfigurations() {

    Position p1;
    p1.setStartingPosition();

    Position p2 = p1;

    p2.castlingRights = 0;

    CHECK(
        computeZobristHash(p1) !=
        computeZobristHash(p2)
    );

    std::cout << "[PASS] Different castling configurations\n";
}


// ============================================================
// INCREMENTAL HASH TESTS
// ============================================================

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

    position.enPassantSquare =
        squareIndex(Square::D6);

    finalizePosition(position);

    CHECK(hasLegalEnPassantCapture(position));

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


// Old EP contribution and castling contribution
// must both be removed during the same move.

void testSimultaneousEnPassantAndCastlingChanges() {

    Position position;

    setupEmptyPosition(position);

    addPiece(position, Piece::W_KING, 4);
    addPiece(position, Piece::W_ROOK, 7);

    addPiece(position, Piece::B_KING, 60);

    // Legal en-passant opportunity for White.
    addPiece(position, Piece::W_PAWN, 36);
    addPiece(position, Piece::B_PAWN, 35);

    position.castlingRights = WHITE_KING_SIDE;

    position.enPassantSquare =
        squareIndex(Square::D6);

    finalizePosition(position);

    CHECK(hasLegalEnPassantCapture(position));

    Move move{
        Square::E1, Square::F1,
        PieceType::QUEEN, MoveFlag::QUIET
    };

    verifyIncrementalHash(position, move);

    std::cout << "[PASS] Simultaneous en-passant and castling updates\n";
}


// ============================================================
// MAIN
// ============================================================

int main() {

    std::cout << "\nKnightfall Zobrist Tests\n\n";

    testDeterministicHash();
    testPieceSquareHashing();
    testSideToMoveHashing();
    testCastlingHashing();

    testEnPassantIgnoredWithoutCapturer();
    testEnPassantHashing();
    testEnPassantIgnoredWhenPinned();
    testEnPassantFileRepresentation();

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

