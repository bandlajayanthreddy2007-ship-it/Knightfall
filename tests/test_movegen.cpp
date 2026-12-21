
#include "core/movegen.hpp"
#include "core/bitboard.hpp"

#include <cstdlib>
#include <iostream>
#include <algorithm>

using namespace knightfall;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition             \
                      << " at line " << __LINE__ << '\n';     \
            std::exit(EXIT_FAILURE);                          \
        }                                                     \
    } while (false)


bool hasMove(
    const std::vector<Move>& moves,
    Square from,
    Square to,
    MoveFlag flag = MoveFlag::QUIET
) {

    return std::any_of(
        moves.begin(),
        moves.end(),
        [&](const Move& move) {
            return move.from == from &&
                   move.to == to &&
                   move.flag == flag;
        }
    );
}


void clearPosition(Position& position) {

    position.board.clear();
    position.board.updateOccupancy();

    position.sideToMove = Color::WHITE;
    position.castlingRights = 0;
    position.enPassantSquare = -1;
}


void testStartingPosition() {

    Position position;
    position.setStartingPosition();

    const auto moves = generatePseudoLegalMoves(position);

    // Standard chess starting position has 20 pseudo-legal moves.
    CHECK(moves.size() == 20);

    CHECK(hasMove(moves, Square::E2, Square::E3));
    CHECK(hasMove(moves, Square::E2, Square::E4,
                  MoveFlag::DOUBLE_PAWN_PUSH));

    CHECK(hasMove(moves, Square::G1, Square::F3));
    CHECK(hasMove(moves, Square::B1, Square::C3));
}


void testPawnMoves() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 12); // E2
    position.board.updateOccupancy();

    auto moves = generatePseudoLegalMoves(position);

    CHECK(hasMove(moves, Square::E2, Square::E3));
    CHECK(hasMove(moves, Square::E2, Square::E4,
                  MoveFlag::DOUBLE_PAWN_PUSH));

    // Add an enemy piece on D3.
    setBit(position.board.pieces[pieceIndex(Piece::B_KNIGHT)], 19);
    position.board.updateOccupancy();

    moves = generatePseudoLegalMoves(position);

    CHECK(hasMove(moves, Square::E2, Square::D3,
                  MoveFlag::CAPTURE));
}


void testPromotions() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 48); // A7
    position.board.updateOccupancy();

    auto moves = generatePseudoLegalMoves(position);

    int promotionCount = 0;

    for (const Move& move : moves) {
        if (move.from == Square::A7 &&
            move.to == Square::A8 &&
            move.isPromotion()) {
            ++promotionCount;
        }
    }

    CHECK(promotionCount == 4);
}


void testEnPassant() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 36); // E5
    setBit(position.board.pieces[pieceIndex(Piece::B_PAWN)], 35); // D5

    position.board.updateOccupancy();

    position.enPassantSquare = 43; // D6

    const auto moves = generatePseudoLegalMoves(position);

    CHECK(hasMove(
        moves,
        Square::E5,
        Square::D6,
        MoveFlag::EN_PASSANT
    ));
}


void testKnightMoves() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_KNIGHT)], 27); // D4
    position.board.updateOccupancy();

    const auto moves = generatePseudoLegalMoves(position);

    CHECK(hasMove(moves, Square::D4, Square::F5));
    CHECK(hasMove(moves, Square::D4, Square::B5));
    CHECK(hasMove(moves, Square::D4, Square::F3));
    CHECK(hasMove(moves, Square::D4, Square::B3));

    CHECK(moves.size() == 8);
}


void testSlidingMoves() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 27); // D4
    position.board.updateOccupancy();

    auto moves = generatePseudoLegalMoves(position);

    CHECK(moves.size() == 14);
    CHECK(hasMove(moves, Square::D4, Square::D8));
    CHECK(hasMove(moves, Square::D4, Square::A4));

    // Add friendly blocker at D6.
    setBit(position.board.pieces[pieceIndex(Piece::W_PAWN)], 43);
    position.board.updateOccupancy();

    moves = generatePseudoLegalMoves(position);

    CHECK(!hasMove(moves, Square::D4, Square::D7));
    CHECK(!hasMove(moves, Square::D4, Square::D6));
}


void testCastling() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_KING)], 4); // E1
    setBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 7); // H1
    setBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 0); // A1

    position.castlingRights =
        WHITE_KING_SIDE | WHITE_QUEEN_SIDE;

    position.board.updateOccupancy();

    auto moves = generatePseudoLegalMoves(position);

    CHECK(hasMove(moves, Square::E1, Square::G1,
                  MoveFlag::KING_CASTLE));

    CHECK(hasMove(moves, Square::E1, Square::C1,
                  MoveFlag::QUEEN_CASTLE));
}


void testSquareAttacked() {

    Position position;
    clearPosition(position);

    setBit(position.board.pieces[pieceIndex(Piece::W_ROOK)], 0); // A1
    setBit(position.board.pieces[pieceIndex(Piece::B_KING)], 56); // A8

    position.board.updateOccupancy();

    CHECK(isSquareAttacked(
        position.board,
        Square::A8,
        Color::WHITE
    ));

    CHECK(!isSquareAttacked(
        position.board,
        Square::H8,
        Color::WHITE
    ));
}


int main() {

    testStartingPosition();
    testPawnMoves();
    testPromotions();
    testEnPassant();
    testKnightMoves();
    testSlidingMoves();
    testCastling();
    testSquareAttacked();

    std::cout << "All Knightfall move-generation tests passed!\n";

    return EXIT_SUCCESS;
}
