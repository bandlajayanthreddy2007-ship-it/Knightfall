
#pragma once

#include "position.hpp"
#include "eval_params.hpp"

namespace knightfall {

// Evaluates material from White's perspective.
int evaluateMaterial(const Position& position);

// Evaluates material using custom evaluation parameters.
int evaluateMaterial(
    const Position& position,
    const EvalParams& params
);

// Evaluates material and positional factors from White's perspective.
// Uses the default evaluation parameters.
int evaluatePosition(const Position& position);

// Evaluates material and positional factors from White's perspective.
// Uses the supplied evaluation parameters.
int evaluatePosition(
    const Position& position,
    const EvalParams& params
);

} // namespace knightfall

