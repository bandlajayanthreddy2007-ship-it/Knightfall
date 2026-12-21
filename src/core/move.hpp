
#pragma once

#include "types.hpp"

#include <cstdint>
#include <string>

namespace knightfall {

enum class MoveFlag : std::uint8_t {
    QUIET = 0,
    DOUBLE_PAWN_PUSH,
    KING_CASTLE,
    QUEEN_CASTLE,
    CAPTURE,
    EN_PASSANT,
    PROMOTION,
    PROMOTION_CAPTURE
};

struct Move {

    Square from;
    Square to;

    // Used only for promotion moves.
    PieceType promotion = PieceType::QUEEN;

    MoveFlag flag = MoveFlag::QUIET;

    bool isCapture() const;

    bool isPromotion() const;

    std::string toUci() const;

    bool operator==(const Move&) const = default;
};

}
