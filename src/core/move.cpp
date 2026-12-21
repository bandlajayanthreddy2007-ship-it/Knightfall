
#include "core/move.hpp"

namespace knightfall {

bool Move::isCapture() const {

    return flag == MoveFlag::CAPTURE ||
           flag == MoveFlag::EN_PASSANT ||
           flag == MoveFlag::PROMOTION_CAPTURE;
}


bool Move::isPromotion() const {

    return flag == MoveFlag::PROMOTION ||
           flag == MoveFlag::PROMOTION_CAPTURE;
}


std::string Move::toUci() const {

    std::string result;

    result += static_cast<char>('a' + fileOf(from));
    result += static_cast<char>('1' + rankOf(from));

    result += static_cast<char>('a' + fileOf(to));
    result += static_cast<char>('1' + rankOf(to));

    if (isPromotion()) {

        char promotionChar = 'q';

        switch (promotion) {

            case PieceType::KNIGHT:
                promotionChar = 'n';
                break;

            case PieceType::BISHOP:
                promotionChar = 'b';
                break;

            case PieceType::ROOK:
                promotionChar = 'r';
                break;

            case PieceType::QUEEN:
                promotionChar = 'q';
                break;

            default:
                break;
        }

        result += promotionChar;
    }

    return result;
}

}
