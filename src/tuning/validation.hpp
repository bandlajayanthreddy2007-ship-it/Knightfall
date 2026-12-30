#pragma once

#include "tuning/dataset.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace knightfall::tuning {

struct DatasetSplitOptions {
    double validationFraction = 0.20;
    std::uint64_t seed = 42;
};

struct DatasetSplitResult {
    std::vector<PositionSample> trainingSamples;
    std::vector<PositionSample> validationSamples;

    std::size_t trainingGameCount = 0;
    std::size_t validationGameCount = 0;

    std::vector<std::string> errors;

    bool success() const {
        return errors.empty();
    }
};

DatasetSplitResult splitDatasetByGame(
    const std::vector<PositionSample>& samples,
    const DatasetSplitOptions& options = {}
);

} // namespace knightfall::tuning