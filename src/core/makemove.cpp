
#include "core/makemove.hpp"
#include "core/bitboard.hpp"

#include <cassert>

namespace knightfall {

namespace {

Piece pieceAt(const Board& board, int square) {
    for (int i = 0; i < 12; ++i) {
        if (getBit(board.pieces[i], square)) {
            return static_cast<Piece>(i + 1);
        }
    }

    return Piece::NONE;
}

void removePiece(Board& board, Piece piece, int square) {
    assert(isValidPiece(piece));
    clearBit(board.pieces[pieceIndex(piece)], square);
}

void addPiece(Board& board, Piece piece, int square) {
    assert(isValidPiece(piece));
    setBit(board.pieces[pieceIndex(piece)], square);
}

Piece promotedPiece(Color color, PieceType type) {
    const int base = color == Color::WHITE ? 1 : 7;
    return static_cast<Piece>(base + static_cast<int>(type));
}

void updateCastlingRights(
    Position& position,
    Piece movingPiece,
    Piece capturedPiece,
    int from,
    int capturedSquare
) {
    // Moving a king removes both castling rights for that side.
    if (movingPiece == Piece::W_KING) {
        position.clearCastlingRight(WHITE_KING_SIDE);
        position.clearCastlingRight(WHITE_QUEEN_SIDE);
    } else if (movingPiece == Piece::B_KING) {
        position.clearCastlingRight(BLACK_KING_SIDE);
        position.clearCastlingRight(BLACK_QUEEN_SIDE);
    }

    // Moving a rook from its original square removes that right.
    if (movingPiece == Piece::W_ROOK) {
        if (from == 0) position.clearCastlingRight(WHITE_QUEEN_SIDE);
        if (from == 7) position.clearCastlingRight(WHITE_KING_SIDE);
    } else if (movingPiece == Piece::B_ROOK) {
        if (from == 56) position.clearCastlingRight(BLACK_QUEEN_SIDE);
        if (from == 63) position.clearCastlingRight(BLACK_KING_SIDE);
    }

    // Capturing a rook on its original square removes its castling right.
    if (capturedPiece == Piece::W_ROOK) {
        if (capturedSquare == 0) {
            position.clearCastlingRight(WHITE_QUEEN_SIDE);
        } else if (capturedSquare == 7) {
            position.clearCastlingRight(WHITE_KING_SIDE);
        }
    } else if (capturedPiece == Piece::B_ROOK) {
        if (capturedSquare == 56) {
            position.clearCastlingRight(BLACK_QUEEN_SIDE);
        } else if (capturedSquare == 63) {
            position.clearCastlingRight(BLACK_KING_SIDE);
        }
    }
}

void moveCastlingRook(Board& board, Color color, bool kingSide, bool undo) {
    int rookFrom;
    int rookTo;
    Piece rook;

    if (color == Color::WHITE) {
        rook = Piece::W_ROOK;
        rookFrom = kingSide ? 7 : 0;
        rookTo = kingSide ? 5 : 3;
    } else {
        rook = Piece::B_ROOK;
        rookFrom = kingSide ? 63 : 56;
        rookTo = kingSide ? 61 : 59;
    }

    if (undo) {
        removePiece(board, rook, rookTo);
        addPiece(board, rook, rookFrom);
    } else {
        removePiece(board, rook, rookFrom);
        addPiece(board, rook, rookTo);
    }
}

} // anonymous namespace


void makeMove(
    Position& position,
    const Move& move,
    UndoInfo& undo
) {
    Board& board = position.board;

    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    const Piece movingPiece = pieceAt(board, from);

    assert(isValidPiece(movingPiece));
    assert(colorOf(movingPiece) == position.sideToMove);

    const Color us = position.sideToMove;

    // Save the current position state.
    undo.movedPiece = movingPiece;
    undo.previousSideToMove = position.sideToMove;
    undo.previousCastlingRights = position.castlingRights;
    undo.previousEnPassantSquare = position.enPassantSquare;
    undo.previousHalfmoveClock = position.halfmoveClock;
    undo.previousFullmoveNumber = position.fullmoveNumber;

    // Determine the captured piece and its square.
    undo.capturedSquare = to;

    if (move.flag == MoveFlag::EN_PASSANT) {
        const int direction = us == Color::WHITE ? 8 : -8;
        undo.capturedSquare = to - direction;
    }

    undo.capturedPiece = pieceAt(board, undo.capturedSquare);

    // Remove the moving piece from its original square.
    removePiece(board, movingPiece, from);

    // Remove the captured piece, if any.
    if (isValidPiece(undo.capturedPiece)) {
        removePiece(board, undo.capturedPiece, undo.capturedSquare);
    }

    // Add the moving piece or promoted piece to the destination.
    if (move.isPromotion()) {
        addPiece(board, promotedPiece(us, move.promotion), to);
    } else {
        addPiece(board, movingPiece, to);
    }

    // Move the rook during castling.
    if (move.flag == MoveFlag::KING_CASTLE) {
        moveCastlingRook(board, us, true, false);
    } else if (move.flag == MoveFlag::QUEEN_CASTLE) {
        moveCastlingRook(board, us, false, false);
    }

    // Update castling rights.
    updateCastlingRights(
        position,
        movingPiece,
        undo.capturedPiece,
        from,
        undo.capturedSquare
    );

    // Update en passant target.
    position.clearEnPassantSquare();

    if (move.flag == MoveFlag::DOUBLE_PAWN_PUSH) {
        const int direction = us == Color::WHITE ? 8 : -8;
        position.setEnPassantSquare(from + direction);
    }

    // Update the halfmove clock.
    if (typeOf(movingPiece) == PieceType::PAWN ||
        isValidPiece(undo.capturedPiece)) {
        position.halfmoveClock = 0;
    } else {
        ++position.halfmoveClock;
    }

    // Fullmove number increments after Black's move.
    if (us == Color::BLACK) {
        ++position.fullmoveNumber;
    }

    // Switch the side to move.
    position.sideToMove =
        us == Color::WHITE ? Color::BLACK : Color::WHITE;

    board.updateOccupancy();
}


void unmakeMove(
    Position& position,
    const Move& move,
    const UndoInfo& undo
) {
    Board& board = position.board;

    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    const Color us = undo.previousSideToMove;

    // Remove the piece currently occupying the destination.
    const Piece destinationPiece = pieceAt(board, to);
    removePiece(board, destinationPiece, to);

    // Restore the original moving piece.
    addPiece(board, undo.movedPiece, from);

    // Restore the captured piece.
    if (isValidPiece(undo.capturedPiece)) {
        addPiece(board, undo.capturedPiece, undo.capturedSquare);
    }

    // Reverse the rook movement during castling.
    if (move.flag == MoveFlag::KING_CASTLE) {
        moveCastlingRook(board, us, true, true);
    } else if (move.flag == MoveFlag::QUEEN_CASTLE) {
        moveCastlingRook(board, us, false, true);
    }

    // Restore position metadata.
    position.sideToMove = undo.previousSideToMove;
    position.castlingRights = undo.previousCastlingRights;
    position.enPassantSquare = undo.previousEnPassantSquare;
    position.halfmoveClock = undo.previousHalfmoveClock;
    position.fullmoveNumber = undo.previousFullmoveNumber;

    board.updateOccupancy();
}

} // namespace knightfall
