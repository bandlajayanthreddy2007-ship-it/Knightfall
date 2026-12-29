
#pragma once

#include "core/eval_params.hpp"
#include "tuning/dataset.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace knightfall::tuning {

struct TexelObservation {
    double whiteScore = 0.0;
    double target = 0.5;
};

struct TexelLossResult {
    double loss = 0.0;
    std::size_t sampleCount = 0;
    std::vector<std::string> errors;

    bool success() const {
        return errors.empty();
    }
};

// Predicts White's expected game score from a White-relative centipawn score.
// Returns NaN if the score or K is invalid.
double predictWhiteScore(
    double whiteScore,
    double k = 1.0
);

// Calculates mean squared error over already evaluated positions.
TexelLossResult calculateTexelLoss(
    const std::vector<TexelObservation>& observations,
    double k = 1.0
);

// Parses and evaluates dataset FENs using the supplied evaluation parameters,
// then calculates the Texel loss.
TexelLossResult evaluateTexelDataset(
    const std::vector<PositionSample>& samples,
    const EvalParams& params = EvalParams{},
    double k = 1.0
);

} // namespace knightfall::tuning
