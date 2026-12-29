
#pragma once

#include "core/eval_params.hpp"
#include "tuning/dataset.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace knightfall::tuning {

struct OptimizerOptions {
    double k = 1.0;

    // Number of complete coordinate-descent passes.
    std::size_t maxPasses = 2;

    // Stop when the coordinate step reaches this value.
    int minimumStep = 1;

    // Hard limit on candidate parameter evaluations.
    std::size_t maxEvaluations = 10'000;
};

struct OptimizerResult {
    EvalParams params{};

    double initialLoss = 0.0;
    double finalLoss = 0.0;

    std::size_t evaluations = 0;
    std::size_t acceptedChanges = 0;

    std::vector<std::string> errors;

    bool success() const {
        return errors.empty();
    }
};

OptimizerResult optimizeEvalParams(
    const std::vector<PositionSample>& samples,
    const EvalParams& initialParams = EvalParams{},
    const OptimizerOptions& options = {}
);

} // namespace knightfall::tuning
