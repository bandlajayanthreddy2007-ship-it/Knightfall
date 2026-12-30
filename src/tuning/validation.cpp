#include "tuning/validation.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <unordered_set>

namespace knightfall::tuning {

DatasetSplitResult splitDatasetByGame(
    const std::vector<PositionSample>& samples,
    const DatasetSplitOptions& options
) {
    DatasetSplitResult result;

    if (samples.empty()) {
        result.errors.push_back(
            "Cannot split an empty dataset."
        );
        return result;
    }

    if (!std::isfinite(options.validationFraction) ||
        options.validationFraction <= 0.0 ||
        options.validationFraction >= 1.0) {
        result.errors.push_back(
            "Validation fraction must be finite and between 0 and 1."
        );
        return result;
    }

    // Collect unique game IDs.
    std::set<std::size_t> uniqueGameIds;

    for (const PositionSample& sample : samples) {
        uniqueGameIds.insert(sample.gameIndex);
    }

    if (uniqueGameIds.size() < 2) {
        result.errors.push_back(
            "At least two unique games are required for a dataset split."
        );
        return result;
    }

    std::vector<std::size_t> gameIds(
        uniqueGameIds.begin(),
        uniqueGameIds.end()
    );

    // Shuffle game IDs, not individual positions.
    std::mt19937_64 generator(options.seed);
    std::shuffle(
        gameIds.begin(),
        gameIds.end(),
        generator
    );

    const std::size_t totalGames = gameIds.size();

    std::size_t validationGameCount =
        static_cast<std::size_t>(
            std::llround(
                static_cast<double>(totalGames) *
                options.validationFraction
            )
        );

    // Both partitions must contain at least one game.
    validationGameCount = std::max<std::size_t>(
        1,
        validationGameCount
    );

    validationGameCount = std::min(
        validationGameCount,
        totalGames - 1
    );

    std::unordered_set<std::size_t> validationGameIds;

    validationGameIds.reserve(validationGameCount);

    for (std::size_t i = 0; i < validationGameCount; ++i) {
        validationGameIds.insert(gameIds[i]);
    }

    result.trainingSamples.reserve(samples.size());
    result.validationSamples.reserve(samples.size());

    // Preserve original sample order within each partition.
    for (const PositionSample& sample : samples) {
        if (validationGameIds.contains(sample.gameIndex)) {
            result.validationSamples.push_back(sample);
        } else {
            result.trainingSamples.push_back(sample);
        }
    }

    result.validationGameCount = validationGameCount;
    result.trainingGameCount = totalGames - validationGameCount;

    if (result.trainingSamples.empty() ||
        result.validationSamples.empty()) {
        result.errors.push_back(
            "Dataset split produced an empty partition."
        );

        result.trainingSamples.clear();
        result.validationSamples.clear();

        result.trainingGameCount = 0;
        result.validationGameCount = 0;
    }

    return result;
}

} // namespace knightfall::tuning