
#include "core/position.hpp"
#include "core/bitboard.hpp"
#include "core/zobrist.hpp"

#include <cassert>

namespace knightfall {

void Position::setStartingPosition() {

    board.setStartingPosition();

    sideToMove = Color::WHITE;
    castlingRights = ALL_CASTLING_RIGHTS;
    enPassantSquare = -1;
    halfmoveClock = 0;
    fullmoveNumber = 1;

    // Initialize the Zobrist hash for the starting position.
    zobristHash = computeZobristHash(*this);
}


bool Position::hasCastlingRight(std::uint8_t right) const {

    return (castlingRights & right) != 0;
}


void Position::clearCastlingRight(std::uint8_t right) {

    castlingRights &= static_cast<std::uint8_t>(~right);
}


void Position::setEnPassantSquare(int square) {

    assert(square >= 0 && square < 64);

    enPassantSquare = square;
}


void Position::clearEnPassantSquare() {

    enPassantSquare = -1;
}


ValidationResult Position::validate() const {

    ValidationResult result;

    // -------------------------------------------------
    // 1. Check overlapping pieces and calculate occupancy
    // -------------------------------------------------

    Bitboard calculatedWhite = EMPTY_BB;
    Bitboard calculatedBlack = EMPTY_BB;
    Bitboard calculatedAll = EMPTY_BB;

    for (int i = 0; i < 12; ++i) {

        Bitboard current = board.pieces[i];

        if ((calculatedAll & current) != EMPTY_BB) {
            result.addError("Two or more pieces occupy the same square.");
        }

        calculatedAll |= current;

        if (i < 6) {
            calculatedWhite |= current;
        }
        else {
            calculatedBlack |= current;
        }
    }

    if (calculatedWhite != board.whiteOccupancy) {
        result.addError("White occupancy does not match piece bitboards.");
    }

    if (calculatedBlack != board.blackOccupancy) {
        result.addError("Black occupancy does not match piece bitboards.");
    }

    if (calculatedAll != board.allOccupancy) {
        result.addError("Total occupancy does not match piece bitboards.");
    }


    // -------------------------------------------------
    // 2. Check king counts
    // -------------------------------------------------

    const Bitboard whiteKing = board.pieces[5];
    const Bitboard blackKing = board.pieces[11];

    const int whiteKingCount = countBits(whiteKing);
    const int blackKingCount = countBits(blackKing);

    if (whiteKingCount != 1) {
        result.addError("Position must contain exactly one white king.");
    }

    if (blackKingCount != 1) {
        result.addError("Position must contain exactly one black king.");
    }


    // -------------------------------------------------
    // 3. Check pawns on first and eighth ranks
    // -------------------------------------------------

    const Bitboard forbiddenRanks = rankMask(0) | rankMask(7);

    const Bitboard whitePawns = board.pieces[0];
    const Bitboard blackPawns = board.pieces[6];

    if ((whitePawns & forbiddenRanks) != EMPTY_BB) {
        result.addError("White pawn found on rank 1 or rank 8.");
    }

    if ((blackPawns & forbiddenRanks) != EMPTY_BB) {
        result.addError("Black pawn found on rank 1 or rank 8.");
    }


    // -------------------------------------------------
    // 4. Check whether kings are adjacent
    // -------------------------------------------------

    if (whiteKingCount == 1 && blackKingCount == 1) {

        int whiteSquare = 0;
        int blackSquare = 0;

        while ((whiteKing & squareBB(whiteSquare)) == EMPTY_BB) {
            ++whiteSquare;
        }

        while ((blackKing & squareBB(blackSquare)) == EMPTY_BB) {
            ++blackSquare;
        }

        const int whiteFile = whiteSquare % 8;
        const int whiteRank = whiteSquare / 8;

        const int blackFile = blackSquare % 8;
        const int blackRank = blackSquare / 8;

        const int fileDistance =
            (whiteFile > blackFile)
            ? whiteFile - blackFile
            : blackFile - whiteFile;

        const int rankDistance =
            (whiteRank > blackRank)
            ? whiteRank - blackRank
            : blackRank - whiteRank;

        if (fileDistance <= 1 && rankDistance <= 1) {
            result.addError("White and black kings cannot be adjacent.");
        }
    }


    // -------------------------------------------------
    // 5. Validate castling rights
    // -------------------------------------------------

    if (hasCastlingRight(WHITE_KING_SIDE)) {

        if ((whiteKing & squareBB(4)) == EMPTY_BB ||
            (board.pieces[3] & squareBB(7)) == EMPTY_BB) {

            result.addError(
                "White king-side castling right is inconsistent with king or rook placement."
            );
        }
    }

    if (hasCastlingRight(WHITE_QUEEN_SIDE)) {

        if ((whiteKing & squareBB(4)) == EMPTY_BB ||
            (board.pieces[3] & squareBB(0)) == EMPTY_BB) {

            result.addError(
                "White queen-side castling right is inconsistent with king or rook placement."
            );
        }
    }

    if (hasCastlingRight(BLACK_KING_SIDE)) {

        if ((blackKing & squareBB(60)) == EMPTY_BB ||
            (board.pieces[9] & squareBB(63)) == EMPTY_BB) {

            result.addError(
                "Black king-side castling right is inconsistent with king or rook placement."
            );
        }
    }

    if (hasCastlingRight(BLACK_QUEEN_SIDE)) {

        if ((blackKing & squareBB(60)) == EMPTY_BB ||
            (board.pieces[9] & squareBB(56)) == EMPTY_BB) {

            result.addError(
                "Black queen-side castling right is inconsistent with king or rook placement."
            );
        }
    }


    // -------------------------------------------------
    // 6. Validate en-passant metadata
    // -------------------------------------------------

    if (enPassantSquare < -1 || enPassantSquare >= 64) {

        result.addError("En-passant square is outside the valid range.");

    }
    else if (enPassantSquare != -1) {

        if ((calculatedAll & squareBB(enPassantSquare)) != EMPTY_BB) {

            result.addError("En-passant target square must be empty.");
        }

        const Square epSquare =
            static_cast<Square>(enPassantSquare);

        if (sideToMove == Color::WHITE) {

            if (rankOf(epSquare) != 5) {

                result.addError(
                    "En-passant target must be on rank 6 when White is to move."
                );
            }
            else {

                const int pawnSquare = enPassantSquare - 8;
                const int originalSquare = enPassantSquare + 8;

                if ((board.pieces[6] & squareBB(pawnSquare)) == EMPTY_BB) {
                    result.addError(
                        "Expected black pawn is missing from en-passant position."
                    );
                }

                if ((calculatedAll & squareBB(originalSquare)) != EMPTY_BB) {
                    result.addError(
                        "Original square of the double-pushed black pawn must be empty."
                    );
                }
            }
        }
        else {

            if (rankOf(epSquare) != 2) {

                result.addError(
                    "En-passant target must be on rank 3 when Black is to move."
                );
            }
            else {

                const int pawnSquare = enPassantSquare + 8;
                const int originalSquare = enPassantSquare - 8;

                if ((board.pieces[0] & squareBB(pawnSquare)) == EMPTY_BB) {
                    result.addError(
                        "Expected white pawn is missing from en-passant position."
                    );
                }

                if ((calculatedAll & squareBB(originalSquare)) != EMPTY_BB) {
                    result.addError(
                        "Original square of the double-pushed white pawn must be empty."
                    );
                }
            }
        }
    }


    // -------------------------------------------------
    // 7. Validate move counters
    // -------------------------------------------------

    if (halfmoveClock < 0) {
        result.addError("Halfmove clock cannot be negative.");
    }

    if (fullmoveNumber < 1) {
        result.addError("Fullmove number must be at least 1.");
    }


    return result;
}

}


