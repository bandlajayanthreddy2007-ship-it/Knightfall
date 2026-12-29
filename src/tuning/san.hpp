#pragma once

#include "core/move.hpp"
#include "core/position.hpp"

#include <string>

namespace knightfall::tuning {

// Resolves a SAN token into exactly one legal move.
//
// Returns true if exactly one legal move matches.
// Returns false for invalid, illegal, or ambiguous SAN.
//
// The position is not modified.
bool resolveSAN(
    Position& position,
    const std::string& san,
    Move& resolvedMove,
    std::string* error = nullptr
);

} // namespace knightfall::tuning