
#include "core/movegen.hpp"
#include "core/attacks.hpp"
#include "core/bitboard.hpp"
#include "core/makemove.hpp"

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

void addMove(
    std::vector<Move>& moves,
    int from,
    int to,
    MoveFlag flag = MoveFlag::QUIET
) {
    moves.push_back({
        static_cast<Square>(from),
        static_cast<Square>(to),
        PieceType::QUEEN,
        flag
    });
}

void addPromotionMoves(
    std::vector<Move>& moves,
    int from,
    int to,
    bool capture
) {
    const MoveFlag flag = capture
        ? MoveFlag::PROMOTION_CAPTURE
        : MoveFlag::PROMOTION;

    for (PieceType type : {
        PieceType::QUEEN,
        PieceType::ROOK,
        PieceType::BISHOP,
        PieceType::KNIGHT
    }) {
        moves.push_back({
            static_cast<Square>(from),
            static_cast<Square>(to),
            type,
            flag
        });
    }
}

void generatePawnMoves(
    const Position& position,
    int from,
    std::vector<Move>& moves
) {
    const Board& board = position.board;
    const Color us = position.sideToMove;
    const Color them = us == Color::WHITE
        ? Color::BLACK : Color::WHITE;

    const int direction = us == Color::WHITE ? 8 : -8;
    const int startRank = us == Color::WHITE ? 1 : 6;
    const int promotionRank = us == Color::WHITE ? 7 : 0;

    const int rank = from / 8;
    const int file = from % 8;

    const int oneStep = from + direction;

    if (oneStep >= 0 && oneStep < 64 &&
        !getBit(board.allOccupancy, oneStep)) {

        if (oneStep / 8 == promotionRank) {
            addPromotionMoves(moves, from, oneStep, false);
        } else {
            addMove(moves, from, oneStep);

            const int twoSteps = from + 2 * direction;

            if (rank == startRank &&
                !getBit(board.allOccupancy, twoSteps)) {
                addMove(
                    moves,
                    from,
                    twoSteps,
                    MoveFlag::DOUBLE_PAWN_PUSH
                );
            }
        }
    }

    for (int fileOffset : {-1, 1}) {
        const int targetFile = file + fileOffset;

        if (targetFile < 0 || targetFile >= 8) {
            continue;
        }

        const int target = from + direction + fileOffset;

        if (target < 0 || target >= 64) {
            continue;
        }

        const Piece targetPiece = pieceAt(board, target);

        if (isValidPiece(targetPiece) &&
            colorOf(targetPiece) == them &&
            typeOf(targetPiece) != PieceType::KING) {

            if (target / 8 == promotionRank) {
                addPromotionMoves(moves, from, target, true);
            } else {
                addMove(moves, from, target, MoveFlag::CAPTURE);
            }
        } else if (target == position.enPassantSquare &&
                   targetPiece == Piece::NONE) {

            const int capturedSquare = target - direction;

            const Piece expectedPawn = us == Color::WHITE
                ? Piece::B_PAWN : Piece::W_PAWN;

            if (pieceAt(board, capturedSquare) == expectedPawn) {
                addMove(
                    moves,
                    from,
                    target,
                    MoveFlag::EN_PASSANT
                );
            }
        }
    }
}

void generateLeaperMoves(
    const Board& board,
    int from,
    Bitboard attacks,
    Color us,
    std::vector<Move>& moves
) {
    while (attacks != EMPTY_BB) {
        const int target = popLSB(attacks);
        const Piece targetPiece = pieceAt(board, target);

        if (isValidPiece(targetPiece) &&
            colorOf(targetPiece) == us) {
            continue;
        }

        if (targetPiece == Piece::NONE) {
            addMove(moves, from, target);
        } else if (typeOf(targetPiece) != PieceType::KING) {
            addMove(moves, from, target, MoveFlag::CAPTURE);
        }
    }
}

void generateSlidingMoves(
    const Board& board,
    int from,
    Bitboard attacks,
    Color us,
    std::vector<Move>& moves
) {
    generateLeaperMoves(board, from, attacks, us, moves);
}

void generateCastlingMoves(
    const Position& position,
    int kingSquare,
    std::vector<Move>& moves
) {
    const Color us = position.sideToMove;
    const Board& board = position.board;

    const bool white = us == Color::WHITE;
    const int home = white ? 4 : 60;

    if (kingSquare != home) {
        return;
    }

    const Color enemy = white ? Color::BLACK : Color::WHITE;

    if (isSquareAttacked(
        board,
        static_cast<Square>(home),
        enemy
    )) {
        return;
    }

    const std::uint8_t kingSideRight = white
        ? WHITE_KING_SIDE : BLACK_KING_SIDE;

    const std::uint8_t queenSideRight = white
        ? WHITE_QUEEN_SIDE : BLACK_QUEEN_SIDE;

    const Piece rook = white ? Piece::W_ROOK : Piece::B_ROOK;

    // Kingside castling.
    if (position.hasCastlingRight(kingSideRight) &&
        pieceAt(board, home + 3) == rook &&
        !getBit(board.allOccupancy, home + 1) &&
        !getBit(board.allOccupancy, home + 2) &&
        !isSquareAttacked(
            board, static_cast<Square>(home + 1), enemy
        ) &&
        !isSquareAttacked(
            board, static_cast<Square>(home + 2), enemy
        )) {

        addMove(
            moves, home, home + 2, MoveFlag::KING_CASTLE
        );
    }

    // Queenside castling.
    if (position.hasCastlingRight(queenSideRight) &&
        pieceAt(board, home - 4) == rook &&
        !getBit(board.allOccupancy, home - 1) &&
        !getBit(board.allOccupancy, home - 2) &&
        !getBit(board.allOccupancy, home - 3) &&
        !isSquareAttacked(
            board, static_cast<Square>(home - 1), enemy
        ) &&
        !isSquareAttacked(
            board, static_cast<Square>(home - 2), enemy
        )) {

        addMove(
            moves, home, home - 2, MoveFlag::QUEEN_CASTLE
        );
    }
}

} // anonymous namespace


bool isSquareAttacked(
    const Board& board,
    Square square,
    Color attacker
) {
    const int target = squareIndex(square);

    // Pawn attacks.
    const int pawnIndex = attacker == Color::WHITE ? 0 : 6;
    Bitboard pawns = board.pieces[pawnIndex];

    while (pawns != EMPTY_BB) {
        const int from = popLSB(pawns);

        if (getBit(
            pawnAttacks(attacker, static_cast<Square>(from)),
            target
        )) {
            return true;
        }
    }

    // Knight attacks.
    const int knightIndex = attacker == Color::WHITE ? 1 : 7;
    Bitboard knights = board.pieces[knightIndex];

    while (knights != EMPTY_BB) {
        const int from = popLSB(knights);

        if (getBit(
            knightAttacks(static_cast<Square>(from)),
            target
        )) {
            return true;
        }
    }

    // Bishop and queen diagonal attacks.
    const int bishopIndex = attacker == Color::WHITE ? 2 : 8;
    const int queenIndex = attacker == Color::WHITE ? 4 : 10;

    Bitboard diagonalPieces =
        board.pieces[bishopIndex] |
        board.pieces[queenIndex];

    while (diagonalPieces != EMPTY_BB) {
        const int from = popLSB(diagonalPieces);

        if (getBit(
            bishopAttacks(
                static_cast<Square>(from),
                board.allOccupancy
            ),
            target
        )) {
            return true;
        }
    }

    // Rook and queen straight-line attacks.
    const int rookIndex = attacker == Color::WHITE ? 3 : 9;

    Bitboard straightPieces =
        board.pieces[rookIndex] |
        board.pieces[queenIndex];

    while (straightPieces != EMPTY_BB) {
        const int from = popLSB(straightPieces);

        if (getBit(
            rookAttacks(
                static_cast<Square>(from),
                board.allOccupancy
            ),
            target
        )) {
            return true;
        }
    }

    // King attacks.
    const int kingIndex = attacker == Color::WHITE ? 5 : 11;
    Bitboard kings = board.pieces[kingIndex];

    while (kings != EMPTY_BB) {
        const int from = popLSB(kings);

        if (getBit(
            kingAttacks(static_cast<Square>(from)),
            target
        )) {
            return true;
        }
    }

    return false;
}


std::vector<Move> generatePseudoLegalMoves(
    const Position& position
) {
    std::vector<Move> moves;

    const Board& board = position.board;
    const Color us = position.sideToMove;

    for (int from = 0; from < 64; ++from) {
        const Piece piece = pieceAt(board, from);

        if (!isValidPiece(piece) || colorOf(piece) != us) {
            continue;
        }

        const Square square = static_cast<Square>(from);

        switch (typeOf(piece)) {
            case PieceType::PAWN:
                generatePawnMoves(position, from, moves);
                break;

            case PieceType::KNIGHT:
                generateLeaperMoves(
                    board, from, knightAttacks(square), us, moves
                );
                break;

            case PieceType::BISHOP:
                generateSlidingMoves(
                    board, from,
                    bishopAttacks(square, board.allOccupancy),
                    us, moves
                );
                break;

            case PieceType::ROOK:
                generateSlidingMoves(
                    board, from,
                    rookAttacks(square, board.allOccupancy),
                    us, moves
                );
                break;

            case PieceType::QUEEN:
                generateSlidingMoves(
                    board, from,
                    queenAttacks(square, board.allOccupancy),
                    us, moves
                );
                break;

            case PieceType::KING:
                generateLeaperMoves(
                    board, from, kingAttacks(square), us, moves
                );
                generateCastlingMoves(position, from, moves);
                break;
        }
    }

    return moves;
}


bool isKingInCheck(
    const Position& position,
    Color color
) {
    const int kingIndex = color == Color::WHITE ? 5 : 11;

    Bitboard kingBitboard = position.board.pieces[kingIndex];

    if (countBits(kingBitboard) != 1) {
        return false;
    }

    const int kingSquare = popLSB(kingBitboard);

    const Color enemy = color == Color::WHITE
        ? Color::BLACK : Color::WHITE;

    return isSquareAttacked(
        position.board,
        static_cast<Square>(kingSquare),
        enemy
    );
}


std::vector<Move> generateLegalMoves(
    Position& position
) {
    std::vector<Move> legalMoves;

    const Color us = position.sideToMove;

    const std::vector<Move> pseudoLegalMoves =
        generatePseudoLegalMoves(position);

    for (const Move& move : pseudoLegalMoves) {
        UndoInfo undo;

        makeMove(position, move, undo);

        const bool illegal = isKingInCheck(position, us);

        unmakeMove(position, move, undo);

        if (!illegal) {
            legalMoves.push_back(move);
        }
    }

    return legalMoves;
}

} // namespace knightfall


