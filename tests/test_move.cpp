
#include "core/move.hpp"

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


void testNormalMove() {

    Move move{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::DOUBLE_PAWN_PUSH
    };

    CHECK(!move.isCapture());
    CHECK(!move.isPromotion());
    CHECK(move.toUci() == "e2e4");
}


void testCapture() {

    Move move{
        Square::E4,
        Square::D5,
        PieceType::QUEEN,
        MoveFlag::CAPTURE
    };

    CHECK(move.isCapture());
    CHECK(!move.isPromotion());
    CHECK(move.toUci() == "e4d5");
}


void testCastling() {

    Move kingSide{
        Square::E1,
        Square::G1,
        PieceType::QUEEN,
        MoveFlag::KING_CASTLE
    };

    Move queenSide{
        Square::E1,
        Square::C1,
        PieceType::QUEEN,
        MoveFlag::QUEEN_CASTLE
    };

    CHECK(!kingSide.isCapture());
    CHECK(kingSide.toUci() == "e1g1");
    CHECK(queenSide.toUci() == "e1c1");
}


void testEnPassant() {

    Move move{
        Square::E5,
        Square::D6,
        PieceType::QUEEN,
        MoveFlag::EN_PASSANT
    };

    CHECK(move.isCapture());
    CHECK(!move.isPromotion());
    CHECK(move.toUci() == "e5d6");
}


void testPromotions() {

    Move queenPromotion{
        Square::E7,
        Square::E8,
        PieceType::QUEEN,
        MoveFlag::PROMOTION
    };

    Move knightPromotion{
        Square::E7,
        Square::E8,
        PieceType::KNIGHT,
        MoveFlag::PROMOTION
    };

    Move bishopPromotion{
        Square::E7,
        Square::E8,
        PieceType::BISHOP,
        MoveFlag::PROMOTION
    };

    Move rookPromotion{
        Square::E7,
        Square::E8,
        PieceType::ROOK,
        MoveFlag::PROMOTION
    };

    CHECK(queenPromotion.isPromotion());
    CHECK(queenPromotion.toUci() == "e7e8q");
    CHECK(knightPromotion.toUci() == "e7e8n");
    CHECK(bishopPromotion.toUci() == "e7e8b");
    CHECK(rookPromotion.toUci() == "e7e8r");
}


void testPromotionCapture() {

    Move move{
        Square::E7,
        Square::D8,
        PieceType::QUEEN,
        MoveFlag::PROMOTION_CAPTURE
    };

    CHECK(move.isCapture());
    CHECK(move.isPromotion());
    CHECK(move.toUci() == "e7d8q");
}


void testMoveEquality() {

    Move first{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::DOUBLE_PAWN_PUSH
    };

    Move second{
        Square::E2,
        Square::E4,
        PieceType::QUEEN,
        MoveFlag::DOUBLE_PAWN_PUSH
    };

    CHECK(first == second);
}


int main() {

    testNormalMove();
    testCapture();
    testCastling();
    testEnPassant();
    testPromotions();
    testPromotionCapture();
    testMoveEquality();

    std::cout << "All Knightfall move tests passed!\n";

    return EXIT_SUCCESS;
}
