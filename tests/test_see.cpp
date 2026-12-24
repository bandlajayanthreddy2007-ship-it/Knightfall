#include "core/see.hpp"

#include "core/bitboard.hpp"

#include <cstdlib>
#include <iostream>

using namespace knightfall;

namespace {

int failures = 0;

void expectEqual(const char* name, int actual, int expected) {
    if (actual != expected) {
        std::cerr << "FAIL: " << name
                  << " (expected " << expected
                  << ", got " << actual << ")\n";
        ++failures;
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

void putPiece(Position& position, Piece piece, Square square) {
    setBit(
        position.board.pieces[pieceIndex(piece)],
        squareIndex(square)
    );
}

Position makePosition() {
    Position position{};
    position.board.clear();
    return position;
}

void testWinningCapture() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_ROOK, Square::A1);
    putPiece(position, Piece::B_KNIGHT, Square::A8);
    position.board.updateOccupancy();

    const Move capture{
        Square::A1, Square::A8,
        PieceType::QUEEN, MoveFlag::CAPTURE
    };

    expectEqual(
        "Winning capture: rook takes undefended knight",
        staticExchangeEvaluation(position, capture),
        300
    );
}

void testLosingCapture() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_QUEEN, Square::A1);
    putPiece(position, Piece::B_PAWN, Square::A8);
    putPiece(position, Piece::B_ROOK, Square::H8);
    position.board.updateOccupancy();

    const Move capture{
        Square::A1, Square::A8,
        PieceType::QUEEN, MoveFlag::CAPTURE
    };

    expectEqual(
        "Losing capture: queen takes pawn and is recaptured",
        staticExchangeEvaluation(position, capture),
        -800
    );
}

void testEqualExchange() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_ROOK, Square::A1);
    putPiece(position, Piece::B_ROOK, Square::H8);
    putPiece(position, Piece::B_KNIGHT, Square::A8);
    position.board.updateOccupancy();

    const Move capture{
        Square::A1, Square::A8,
        PieceType::QUEEN, MoveFlag::CAPTURE
    };

    expectEqual(
        "Rook takes knight and is recaptured by rook",
        staticExchangeEvaluation(position, capture),
        -200
    );
}

void testEnPassant() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_PAWN, Square::E5);
    putPiece(position, Piece::B_PAWN, Square::D5);
    position.board.updateOccupancy();

    const Move capture{
        Square::E5, Square::D6,
        PieceType::QUEEN, MoveFlag::EN_PASSANT
    };

    expectEqual(
        "En passant captures the pawn on its actual square",
        staticExchangeEvaluation(position, capture),
        100
    );
}

void testPromotionCapture() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_PAWN, Square::G7);
    putPiece(position, Piece::B_ROOK, Square::H8);
    position.board.updateOccupancy();

    const Move capture{
        Square::G7, Square::H8,
        PieceType::QUEEN, MoveFlag::PROMOTION_CAPTURE
    };

    expectEqual(
        "Queen promotion capture includes promotion gain",
        staticExchangeEvaluation(position, capture),
        1300
    );
}

void testXrayAttacker() {
    Position position = makePosition();
    position.sideToMove = Color::WHITE;

    putPiece(position, Piece::W_KNIGHT, Square::B6);
    putPiece(position, Piece::W_BISHOP, Square::C6);
    putPiece(position, Piece::B_KNIGHT, Square::A8);
    putPiece(position, Piece::B_ROOK, Square::H8);
    position.board.updateOccupancy();

    const Move capture{
        Square::B6, Square::A8,
        PieceType::QUEEN, MoveFlag::CAPTURE
    };

    expectEqual(
        "X-ray bishop recaptures after rook exchange",
        staticExchangeEvaluation(position, capture),
        300
    );
}

} // namespace

int main() {
    testWinningCapture();
    testLosingCapture();
    testEqualExchange();
    testEnPassant();
    testPromotionCapture();
    testXrayAttacker();

    if (failures != 0) {
        std::cerr << failures << " SEE test(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All SEE tests passed.\n";
    return EXIT_SUCCESS;
}
