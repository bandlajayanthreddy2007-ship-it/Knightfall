#include "tuning/validation.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <utility>
#include <vector>

using namespace knightfall;
using namespace knightfall::tuning;

namespace {

std::vector<PositionSample> createTestDataset(
    std::size_t gameCount = 10,
    std::size_t positionsPerGame = 3
) {
    std::vector<PositionSample> samples;

    for (std::size_t game = 0; game < gameCount; ++game) {
        for (std::size_t ply = 0;
             ply < positionsPerGame;
             ++ply) {

            samples.push_back({
                "test_fen_game_" + std::to_string(game) +
                "_ply_" + std::to_string(ply),

                0.5,
                game,
                ply
            });
        }
    }

    return samples;
}

void testEmptyDatasetIsRejected() {
    const DatasetSplitResult result =
        splitDatasetByGame({});

    assert(!result.success());
    assert(!result.errors.empty());
}

void testSingleGameDatasetIsRejected() {
    const DatasetSplitResult result =
        splitDatasetByGame(createTestDataset(1, 5));

    assert(!result.success());
    assert(!result.errors.empty());
}

void testInvalidValidationFractionIsRejected() {
    DatasetSplitOptions options;
    options.validationFraction = 0.0;

    const DatasetSplitResult zeroResult =
        splitDatasetByGame(createTestDataset(), options);

    assert(!zeroResult.success());

    options.validationFraction = 1.0;

    const DatasetSplitResult oneResult =
        splitDatasetByGame(createTestDataset(), options);

    assert(!oneResult.success());

    options.validationFraction = -0.2;

    const DatasetSplitResult negativeResult =
        splitDatasetByGame(createTestDataset(), options);

    assert(!negativeResult.success());

    options.validationFraction =
        std::numeric_limits<double>::infinity();

    const DatasetSplitResult infiniteResult =
        splitDatasetByGame(createTestDataset(), options);

    assert(!infiniteResult.success());

    options.validationFraction =
        std::numeric_limits<double>::quiet_NaN();

    const DatasetSplitResult nanResult =
        splitDatasetByGame(createTestDataset(), options);

    assert(!nanResult.success());
}

void testSplitUsesExpectedGameCounts() {
    DatasetSplitOptions options;
    options.validationFraction = 0.20;
    options.seed = 42;

    const DatasetSplitResult result =
        splitDatasetByGame(createTestDataset(10, 3), options);

    assert(result.success());

    assert(result.trainingGameCount == 8);
    assert(result.validationGameCount == 2);

    assert(result.trainingSamples.size() == 24);
    assert(result.validationSamples.size() == 6);
}

void testNoGameAppearsInBothPartitions() {
    DatasetSplitOptions options;
    options.validationFraction = 0.20;
    options.seed = 42;

    const DatasetSplitResult result =
        splitDatasetByGame(createTestDataset(), options);

    assert(result.success());

    std::set<std::size_t> trainingGames;
    std::set<std::size_t> validationGames;

    for (const PositionSample& sample : result.trainingSamples) {
        trainingGames.insert(sample.gameIndex);
    }

    for (const PositionSample& sample : result.validationSamples) {
        validationGames.insert(sample.gameIndex);
    }

    for (const std::size_t gameIndex : trainingGames) {
        assert(!validationGames.contains(gameIndex));
    }

    assert(trainingGames.size() == result.trainingGameCount);
    assert(validationGames.size() == result.validationGameCount);
}

void testEverySampleIsAssignedExactlyOnce() {
    const std::vector<PositionSample> original =
        createTestDataset(10, 3);

    DatasetSplitOptions options;
    options.validationFraction = 0.20;
    options.seed = 42;

    const DatasetSplitResult result =
        splitDatasetByGame(original, options);

    assert(result.success());

    assert(
        result.trainingSamples.size() +
        result.validationSamples.size() ==
        original.size()
    );

    std::set<std::pair<std::size_t, std::size_t>> assigned;

    for (const PositionSample& sample : result.trainingSamples) {
        const bool inserted = assigned.insert({
            sample.gameIndex,
            sample.ply
        }).second;

        assert(inserted);
    }

    for (const PositionSample& sample : result.validationSamples) {
        const bool inserted = assigned.insert({
            sample.gameIndex,
            sample.ply
        }).second;

        assert(inserted);
    }

    assert(assigned.size() == original.size());
}

void testSplitIsDeterministicForSameSeed() {
    const std::vector<PositionSample> samples =
        createTestDataset();

    DatasetSplitOptions options;
    options.validationFraction = 0.20;
    options.seed = 42;

    const DatasetSplitResult first =
        splitDatasetByGame(samples, options);

    const DatasetSplitResult second =
        splitDatasetByGame(samples, options);

    assert(first.success());
    assert(second.success());

    assert(
        first.trainingSamples.size() ==
        second.trainingSamples.size()
    );

    assert(
        first.validationSamples.size() ==
        second.validationSamples.size()
    );

    for (std::size_t i = 0;
         i < first.trainingSamples.size();
         ++i) {

        assert(
            first.trainingSamples[i].fen ==
            second.trainingSamples[i].fen
        );
    }

    for (std::size_t i = 0;
         i < first.validationSamples.size();
         ++i) {

        assert(
            first.validationSamples[i].fen ==
            second.validationSamples[i].fen
        );
    }
}

void testDifferentSeedsCanProduceDifferentSplits() {
    const std::vector<PositionSample> samples =
        createTestDataset(20, 2);

    DatasetSplitOptions firstOptions;
    firstOptions.validationFraction = 0.20;
    firstOptions.seed = 42;

    DatasetSplitOptions secondOptions;
    secondOptions.validationFraction = 0.20;
    secondOptions.seed = 123;

    const DatasetSplitResult first =
        splitDatasetByGame(samples, firstOptions);

    const DatasetSplitResult second =
        splitDatasetByGame(samples, secondOptions);

    assert(first.success());
    assert(second.success());

    bool different = false;

    for (std::size_t i = 0;
         i < first.validationSamples.size();
         ++i) {

        if (first.validationSamples[i].gameIndex !=
            second.validationSamples[i].gameIndex) {
            different = true;
            break;
        }
    }

    assert(different);
}

} // namespace

int main() {
    testEmptyDatasetIsRejected();
    testSingleGameDatasetIsRejected();
    testInvalidValidationFractionIsRejected();
    testSplitUsesExpectedGameCounts();
    testNoGameAppearsInBothPartitions();
    testEverySampleIsAssignedExactlyOnce();
    testSplitIsDeterministicForSameSeed();
    testDifferentSeedsCanProduceDifferentSplits();

    std::cout << "All validation tests passed!\n";
    return 0;
}