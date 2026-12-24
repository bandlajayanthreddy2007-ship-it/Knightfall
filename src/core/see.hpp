#pragma once

#include "core/move.hpp"
#include "core/position.hpp"

namespace knightfall {

// Returns the approximate material gain of a capture, in centipawns.
// Positive values favour the side making the initial capture.
// Non-captures return zero.
//
// This is a pseudo-legal static exchange evaluation: it accounts for
// changing occupancy and x-ray attacks, but does not fully validate pins.
int staticExchangeEvaluation(
    const Position& position,
    const Move& move
);

} // namespace knightfall
