
#pragma once

#include "tuning/replay.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace knightfall::tuning {

struct PositionSample {
    std::string fen;
    double target = 0.5;

    std::size_t gameIndex = 0;
    std::size_t ply = 0;
};

struct DatasetResult {
    std::vector<PositionSample> samples;
    std::vector<std::string> errors;
    std::size_t skippedUnfinishedGames = 0;

    bool success() const {
        return errors.empty();
    }
};

DatasetResult extractPositionDataset(
    const ReplayResult& replay,
    bool includeInitialPosition = true
);

bool writeDatasetCSV(
    const std::string& path,
    const std::vector<PositionSample>& samples,
    std::string* error = nullptr
);

DatasetResult readDatasetCSV(const std::string& path);

} // namespace knightfall::tuning