
#include "core/makemove.hpp"
#include "core/bitboard.hpp"
#include "core/zobrist.hpp"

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


// Update the hash contribution of a piece on a square.
void xorPieceSquareHash(
    Position& position,
    Piece piece,
    int square
) {

    assert(isValidPiece(piece));

    position.zobristHash ^=
        zobristPieceSquareKey(
            static_cast<int>(pieceIndex(piece)),
            square
        );
}


Piece promotedPiece(Color color, PieceType type) {

    const int base = color == Color::WHITE ? 1 : 7;

    return static_cast<Piece>(
        base + static_cast<int>(type)
    );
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

        if (from == 0) {
            position.clearCastlingRight(WHITE_QUEEN_SIDE);
        }

        if (from == 7) {
            position.clearCastlingRight(WHITE_KING_SIDE);
        }

    } else if (movingPiece == Piece::B_ROOK) {

        if (from == 56) {
            position.clearCastlingRight(BLACK_QUEEN_SIDE);
        }

        if (from == 63) {
            position.clearCastlingRight(BLACK_KING_SIDE);
        }
    }


    // Capturing a rook on its original square removes that right.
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


void moveCastlingRook(
    Board& board,
    Color color,
    bool kingSide,
    bool undo
) {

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


// ============================================================
// MAKE MOVE
// ============================================================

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


    // --------------------------------------------------------
    // 1. Save previous position state
    // --------------------------------------------------------

    undo.movedPiece = movingPiece;

    undo.previousSideToMove = position.sideToMove;
    undo.previousCastlingRights = position.castlingRights;
    undo.previousEnPassantSquare = position.enPassantSquare;

    undo.previousHalfmoveClock = position.halfmoveClock;
    undo.previousFullmoveNumber = position.fullmoveNumber;

    undo.previousZobristHash = position.zobristHash;


    // --------------------------------------------------------
    // 2. Remove old en-passant hash contribution
    // --------------------------------------------------------

    // An en-passant target contributes to the hash only
    // when a legal en-passant capture was available.
    if (hasLegalEnPassantCapture(position)) {

        position.zobristHash ^=
            zobristEnPassantKey(
                position.enPassantSquare % 8
            );
    }


    // --------------------------------------------------------
    // 3. Determine captured piece and square
    // --------------------------------------------------------

    undo.capturedSquare = to;

    if (move.flag == MoveFlag::EN_PASSANT) {

        const int direction =
            us == Color::WHITE ? 8 : -8;

        undo.capturedSquare = to - direction;
    }

    undo.capturedPiece =
        pieceAt(board, undo.capturedSquare);


    // --------------------------------------------------------
    // 4. Update piece-square hash contributions
    // --------------------------------------------------------

    // Remove moving piece from its original square.
    xorPieceSquareHash(position, movingPiece, from);


    // Remove captured piece from its square.
    if (isValidPiece(undo.capturedPiece)) {

        xorPieceSquareHash(
            position,
            undo.capturedPiece,
            undo.capturedSquare
        );
    }


    // Add moving or promoted piece to destination.
    if (move.isPromotion()) {

        const Piece promoted = promotedPiece(
            us,
            move.promotion
        );

        xorPieceSquareHash(position, promoted, to);

    } else {

        xorPieceSquareHash(position, movingPiece, to);
    }


    // --------------------------------------------------------
    // 5. Update board pieces
    // --------------------------------------------------------

    removePiece(board, movingPiece, from);

    if (isValidPiece(undo.capturedPiece)) {

        removePiece(
            board,
            undo.capturedPiece,
            undo.capturedSquare
        );
    }


    if (move.isPromotion()) {

        addPiece(
            board,
            promotedPiece(us, move.promotion),
            to
        );

    } else {

        addPiece(board, movingPiece, to);
    }


    // --------------------------------------------------------
    // 6. Castling rook movement and hash update
    // --------------------------------------------------------

    if (move.flag == MoveFlag::KING_CASTLE ||
        move.flag == MoveFlag::QUEEN_CASTLE) {

        const bool kingSide =
            move.flag == MoveFlag::KING_CASTLE;

        const Piece rook =
            us == Color::WHITE
            ? Piece::W_ROOK
            : Piece::B_ROOK;

        const int rookFrom =
            us == Color::WHITE
            ? (kingSide ? 7 : 0)
            : (kingSide ? 63 : 56);

        const int rookTo =
            us == Color::WHITE
            ? (kingSide ? 5 : 3)
            : (kingSide ? 61 : 59);


        // Update rook hash contribution.
        xorPieceSquareHash(position, rook, rookFrom);
        xorPieceSquareHash(position, rook, rookTo);


        moveCastlingRook(
            board,
            us,
            kingSide,
            false
        );
    }


    // --------------------------------------------------------
    // 7. Update castling rights and hash
    // --------------------------------------------------------

    const std::uint8_t oldCastlingRights =
        position.castlingRights;

    updateCastlingRights(
        position,
        movingPiece,
        undo.capturedPiece,
        from,
        undo.capturedSquare
    );

    if (oldCastlingRights != position.castlingRights) {

        position.zobristHash ^=
            zobristCastlingKey(oldCastlingRights);

        position.zobristHash ^=
            zobristCastlingKey(position.castlingRights);
    }


    // --------------------------------------------------------
    // 8. Update en-passant target
    // --------------------------------------------------------

    // Remove the previous target.
    // Its hash contribution was already removed in step 2.
    position.clearEnPassantSquare();

    // A double pawn push creates a new en-passant target.
    if (move.flag == MoveFlag::DOUBLE_PAWN_PUSH) {

        const int direction =
            us == Color::WHITE ? 8 : -8;

        position.setEnPassantSquare(from + direction);
    }


    // --------------------------------------------------------
    // 9. Update move counters
    // --------------------------------------------------------

    if (typeOf(movingPiece) == PieceType::PAWN ||
        isValidPiece(undo.capturedPiece)) {

        position.halfmoveClock = 0;

    } else {

        ++position.halfmoveClock;
    }


    if (us == Color::BLACK) {
        ++position.fullmoveNumber;
    }


    // --------------------------------------------------------
    // 10. Switch side to move and update hash
    // --------------------------------------------------------

    position.sideToMove =
        us == Color::WHITE
        ? Color::BLACK
        : Color::WHITE;

    position.zobristHash ^=
        zobristSideToMoveKey();


    // --------------------------------------------------------
    // 11. Update occupancy
    // --------------------------------------------------------

    board.updateOccupancy();


    // --------------------------------------------------------
    // 12. Add new en-passant hash contribution
    // --------------------------------------------------------

    // The opponent's legal en-passant availability must be
    // evaluated after the side switch and board update.
    if (hasLegalEnPassantCapture(position)) {

        position.zobristHash ^=
            zobristEnPassantKey(
                position.enPassantSquare % 8
            );
    }
}


// ============================================================
// UNMAKE MOVE
// ============================================================

void unmakeMove(
    Position& position,
    const Move& move,
    const UndoInfo& undo
) {

    Board& board = position.board;

    const int from = squareIndex(move.from);
    const int to = squareIndex(move.to);

    const Color us = undo.previousSideToMove;


    // --------------------------------------------------------
    // 1. Remove piece currently occupying destination
    // --------------------------------------------------------

    const Piece destinationPiece =
        pieceAt(board, to);

    removePiece(board, destinationPiece, to);


    // --------------------------------------------------------
    // 2. Restore original moving piece
    // --------------------------------------------------------

    addPiece(board, undo.movedPiece, from);


    // --------------------------------------------------------
    // 3. Restore captured piece
    // --------------------------------------------------------

    if (isValidPiece(undo.capturedPiece)) {

        addPiece(
            board,
            undo.capturedPiece,
            undo.capturedSquare
        );
    }


    // --------------------------------------------------------
    // 4. Reverse castling rook movement
    // --------------------------------------------------------

    if (move.flag == MoveFlag::KING_CASTLE) {

        moveCastlingRook(
            board,
            us,
            true,
            true
        );

    } else if (move.flag == MoveFlag::QUEEN_CASTLE) {

        moveCastlingRook(
            board,
            us,
            false,
            true
        );
    }


    // --------------------------------------------------------
    // 5. Restore previous position metadata
    // --------------------------------------------------------

    position.sideToMove = undo.previousSideToMove;

    position.castlingRights = undo.previousCastlingRights;

    position.enPassantSquare = undo.previousEnPassantSquare;

    position.halfmoveClock = undo.previousHalfmoveClock;

    position.fullmoveNumber = undo.previousFullmoveNumber;


    // --------------------------------------------------------
    // 6. Restore previous Zobrist hash
    // --------------------------------------------------------

    position.zobristHash = undo.previousZobristHash;


    // --------------------------------------------------------
    // 7. Restore occupancy
    // --------------------------------------------------------

    board.updateOccupancy();
}

} // namespace knightfall
