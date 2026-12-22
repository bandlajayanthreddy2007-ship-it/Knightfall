#pragma once

#include "position.hpp"

namespace knightfall {

// Evaluates material from White's perspective.
int evaluateMaterial(const Position& position);

// Evaluates material and positional factors from White's perspective.
// Positive score favours White.
// Negative score favours Black.
int evaluatePosition(const Position& position);

}

