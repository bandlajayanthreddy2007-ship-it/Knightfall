
#include "tuning/dataset.hpp"
#include "tuning/optimizer.hpp"
#include "tuning/texel.hpp"
#include "tuning/validation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace knightfall;
using namespace knightfall::tuning;

namespace {

constexpr double VALIDATION_FRACTION = 0.20;
constexpr double K = 1.0;

constexpr std::array<std::uint64_t, 5> RANDOM_SEEDS = {
    42, 123, 456, 789, 2026
};

using NamedParameter = std::pair<std::string, int>;

struct RunMetrics {
    std::uint64_t seed = 0;

    std::size_t trainingGames = 0;
    std::size_t validationGames = 0;

    std::size_t trainingPositions = 0;
    std::size_t validationPositions = 0;

    std::size_t evaluations = 0;
    std::size_t acceptedChanges = 0;

    double initialObjective = 0.0;
    double finalObjective = 0.0;

    double baselineTrainingMSE = 0.0;
    double tunedTrainingMSE = 0.0;

    double baselineValidationMSE = 0.0;
    double tunedValidationMSE = 0.0;

    double validationImprovement = 0.0;
    double validationReduction = 0.0;

    std::vector<NamedParameter> parameters;
};

bool printErrors(const std::vector<std::string>& errors) {
    for (const std::string& error : errors) {
        std::cerr << "Error: " << error << '\n';
    }

    return !errors.empty();
}

double calculateMean(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }

    double total = 0.0;

    for (const double value : values) {
        total += value;
    }

    return total / static_cast<double>(values.size());
}

double calculateStandardDeviation(
    const std::vector<double>& values
) {
    if (values.empty()) {
        return 0.0;
    }

    const double mean = calculateMean(values);

    double squaredDifferences = 0.0;

    for (const double value : values) {
        const double difference = value - mean;
        squaredDifferences += difference * difference;
    }

    return std::sqrt(
        squaredDifferences /
        static_cast<double>(values.size())
    );
}

std::vector<NamedParameter> extractParameters(
    const EvalParams& params
) {
    return {
        {"pawnValue", params.pawnValue},
        {"knightValue", params.knightValue},
        {"bishopValue", params.bishopValue},
        {"rookValue", params.rookValue},
        {"queenValue", params.queenValue},

        {"doubledPawnPenalty", params.doubledPawnPenalty},
        {"isolatedPawnPenalty", params.isolatedPawnPenalty},

        {"bishopPairBonus", params.bishopPairBonus},
        {"badBishopPenalty", params.badBishopPenalty},

        {"openFileBonus", params.openFileBonus},
        {"semiOpenFileBonus", params.semiOpenFileBonus},
        {"rookSeventhRankBonus", params.rookSeventhRankBonus},

        {"knightMobilityWeight", params.knightMobilityWeight},
        {"bishopMobilityWeight", params.bishopMobilityWeight},
        {"rookMobilityWeight", params.rookMobilityWeight},
        {"queenMobilityWeight", params.queenMobilityWeight},

        {"knightOutpostBonus", params.knightOutpostBonus},

        {"pawnShieldBonus", params.pawnShieldBonus},
        {"openKingFilePenalty", params.openKingFilePenalty},
        {"semiOpenKingFilePenalty", params.semiOpenKingFilePenalty},
        {"kingSidePlacementBonus", params.kingSidePlacementBonus},

        {"pawnKingPressureWeight", params.pawnKingPressureWeight},
        {"knightKingPressureWeight", params.knightKingPressureWeight},
        {"bishopKingPressureWeight", params.bishopKingPressureWeight},
        {"rookKingPressureWeight", params.rookKingPressureWeight},
        {"queenKingPressureWeight", params.queenKingPressureWeight},
        {"kingKingPressureWeight", params.kingKingPressureWeight},

        {"pawnAdvancementWeight", params.pawnAdvancementWeight},
        {"pawnCentralFileBonus", params.pawnCentralFileBonus},
        {"knightCentralizationWeight", params.knightCentralizationWeight},
        {"bishopCentralizationWeight", params.bishopCentralizationWeight},
        {"rookAdvancementWeight", params.rookAdvancementWeight},
        {"queenCentralizationWeight", params.queenCentralizationWeight},

        {"passedPawnRankBonus", params.passedPawnRankBonus}
    };
}

void printRunMetrics(const RunMetrics& metrics) {
    std::cout
        << "--------------------------------------------------\n";

    std::cout << "SEED: " << metrics.seed << "\n\n";

    std::cout << "Dataset split:\n";

    std::cout << "  Training games: "
              << metrics.trainingGames << '\n';

    std::cout << "  Validation games: "
              << metrics.validationGames << '\n';

    std::cout << "  Training positions: "
              << metrics.trainingPositions << '\n';

    std::cout << "  Validation positions: "
              << metrics.validationPositions << "\n\n";

    std::cout << "Optimization:\n";

    std::cout << "  Evaluations: "
              << metrics.evaluations << '\n';

    std::cout << "  Accepted changes: "
              << metrics.acceptedChanges << '\n';

    std::cout << "  Initial objective: "
              << metrics.initialObjective << '\n';

    std::cout << "  Final objective: "
              << metrics.finalObjective << "\n\n";

    std::cout << "Training performance:\n";

    std::cout << "  Baseline MSE: "
              << metrics.baselineTrainingMSE << '\n';

    std::cout << "  Tuned MSE: "
              << metrics.tunedTrainingMSE << '\n';

    std::cout << "  Improvement: "
              << metrics.baselineTrainingMSE -
                 metrics.tunedTrainingMSE << "\n\n";

    std::cout << "Validation performance:\n";

    std::cout << "  Baseline MSE: "
              << metrics.baselineValidationMSE << '\n';

    std::cout << "  Tuned MSE: "
              << metrics.tunedValidationMSE << '\n';

    std::cout << "  Improvement: "
              << metrics.validationImprovement << '\n';

    std::cout << "  Reduction: "
              << metrics.validationReduction << "%\n";

    if (metrics.validationImprovement > 0.0) {
        std::cout << "  Result: TUNED PARAMETERS BETTER\n";
    } else if (metrics.validationImprovement < 0.0) {
        std::cout << "  Result: BASELINE PARAMETERS BETTER\n";
    } else {
        std::cout << "  Result: EQUAL PERFORMANCE\n";
    }

    std::cout << '\n';
}

bool executeValidationRun(
    const std::vector<PositionSample>& samples,
    std::uint64_t seed,
    RunMetrics& metrics
) {
    metrics.seed = seed;

    // --------------------------------------------------------
    // Split dataset by game
    // --------------------------------------------------------

    DatasetSplitOptions splitOptions;
    splitOptions.validationFraction = VALIDATION_FRACTION;
    splitOptions.seed = seed;

    const DatasetSplitResult split =
        splitDatasetByGame(samples, splitOptions);

    if (!split.success()) {
        return printErrors(split.errors);
    }

    metrics.trainingGames = split.trainingGameCount;
    metrics.validationGames = split.validationGameCount;

    metrics.trainingPositions = split.trainingSamples.size();
    metrics.validationPositions = split.validationSamples.size();

    // --------------------------------------------------------
    // Baseline evaluation
    // --------------------------------------------------------

    const EvalParams defaultParams{};

    const TexelLossResult baselineTraining =
        evaluateTexelDataset(
            split.trainingSamples,
            defaultParams,
            K
        );

    const TexelLossResult baselineValidation =
        evaluateTexelDataset(
            split.validationSamples,
            defaultParams,
            K
        );

    if (!baselineTraining.success()) {
        return printErrors(baselineTraining.errors);
    }

    if (!baselineValidation.success()) {
        return printErrors(baselineValidation.errors);
    }

    // --------------------------------------------------------
    // Optimize using training samples ONLY
    // --------------------------------------------------------

    OptimizerOptions optimizerOptions;
    optimizerOptions.k = K;

    const OptimizerResult optimization =
        optimizeEvalParams(
            split.trainingSamples,
            defaultParams,
            optimizerOptions
        );

    if (!optimization.success()) {
        return printErrors(optimization.errors);
    }

    // --------------------------------------------------------
    // Evaluate tuned parameters
    // --------------------------------------------------------

    const TexelLossResult tunedTraining =
        evaluateTexelDataset(
            split.trainingSamples,
            optimization.params,
            K
        );

    const TexelLossResult tunedValidation =
        evaluateTexelDataset(
            split.validationSamples,
            optimization.params,
            K
        );

    if (!tunedTraining.success()) {
        return printErrors(tunedTraining.errors);
    }

    if (!tunedValidation.success()) {
        return printErrors(tunedValidation.errors);
    }

    // --------------------------------------------------------
    // Store metrics and optimized parameters
    // --------------------------------------------------------

    metrics.evaluations = optimization.evaluations;
    metrics.acceptedChanges = optimization.acceptedChanges;

    metrics.initialObjective = optimization.initialObjective;
    metrics.finalObjective = optimization.finalObjective;

    metrics.baselineTrainingMSE = baselineTraining.loss;
    metrics.tunedTrainingMSE = tunedTraining.loss;

    metrics.baselineValidationMSE = baselineValidation.loss;
    metrics.tunedValidationMSE = tunedValidation.loss;

    metrics.validationImprovement =
        baselineValidation.loss - tunedValidation.loss;

    if (baselineValidation.loss > 0.0) {
        metrics.validationReduction =
            (metrics.validationImprovement /
             baselineValidation.loss) * 100.0;
    }

    metrics.parameters = extractParameters(optimization.params);

    return true;
}

void printParameterValues(
    const std::vector<RunMetrics>& results
) {
    std::cout
        << "\n========== OPTIMIZED PARAMETERS BY SEED ==========\n\n";

    if (results.empty()) {
        std::cout << "No parameter results available.\n";
        return;
    }

    const std::vector<NamedParameter>& reference =
        results.front().parameters;

    std::cout << std::left
              << std::setw(32) << "Parameter";

    for (const RunMetrics& metrics : results) {
        std::cout << std::right
                  << std::setw(10) << metrics.seed;
    }

    std::cout << '\n';

    std::cout << std::string(
        32 + 10 * results.size(),
        '-'
    ) << '\n';

    for (std::size_t parameterIndex = 0;
         parameterIndex < reference.size();
         ++parameterIndex) {

        std::cout << std::left
                  << std::setw(32)
                  << reference[parameterIndex].first;

        for (const RunMetrics& metrics : results) {
            if (parameterIndex >= metrics.parameters.size()) {
                std::cout << std::right
                          << std::setw(10) << "N/A";
                continue;
            }

            std::cout << std::right
                      << std::setw(10)
                      << metrics.parameters[parameterIndex].second;
        }

        std::cout << '\n';
    }

    std::cout << '\n';
}

void printParameterStability(
    const std::vector<RunMetrics>& results
) {
    std::cout
        << "\n========== PARAMETER STABILITY ANALYSIS ==========\n\n";

    if (results.empty()) {
        std::cout << "No parameter results available.\n";
        return;
    }

    const std::vector<NamedParameter>& reference =
        results.front().parameters;

    std::cout << std::left
              << std::setw(32) << "Parameter"
              << std::right
              << std::setw(12) << "Mean"
              << std::setw(12) << "Minimum"
              << std::setw(12) << "Maximum"
              << std::setw(12) << "Range"
              << '\n';

    std::cout << std::string(80, '-') << '\n';

    for (std::size_t parameterIndex = 0;
         parameterIndex < reference.size();
         ++parameterIndex) {

        int minimum = std::numeric_limits<int>::max();
        int maximum = std::numeric_limits<int>::min();

        double total = 0.0;
        std::size_t count = 0;

        for (const RunMetrics& metrics : results) {
            if (parameterIndex >= metrics.parameters.size()) {
                continue;
            }

            const int value =
                metrics.parameters[parameterIndex].second;

            minimum = std::min(minimum, value);
            maximum = std::max(maximum, value);

            total += static_cast<double>(value);
            ++count;
        }

        if (count == 0) {
            continue;
        }

        const double mean =
            total / static_cast<double>(count);

        std::cout << std::left
                  << std::setw(32)
                  << reference[parameterIndex].first
                  << std::right
                  << std::setw(12) << mean
                  << std::setw(12) << minimum
                  << std::setw(12) << maximum
                  << std::setw(12) << (maximum - minimum)
                  << '\n';
    }

    std::cout
        << "\nNote: A zero range means the parameter was identical "
        << "across all runs.\n";

    std::cout
        << "Material values are expected to remain fixed by the "
        << "optimizer configuration.\n";

    std::cout
        << "\n==================================================\n";
}

void printAggregateResults(
    const std::vector<RunMetrics>& results
) {
    std::vector<double> baselineValidation;
    std::vector<double> tunedValidation;
    std::vector<double> validationReductions;

    std::vector<double> baselineTraining;
    std::vector<double> tunedTraining;

    std::size_t tunedWins = 0;
    std::size_t baselineWins = 0;
    std::size_t equalResults = 0;

    for (const RunMetrics& metrics : results) {
        baselineValidation.push_back(
            metrics.baselineValidationMSE
        );

        tunedValidation.push_back(
            metrics.tunedValidationMSE
        );

        validationReductions.push_back(
            metrics.validationReduction
        );

        baselineTraining.push_back(
            metrics.baselineTrainingMSE
        );

        tunedTraining.push_back(
            metrics.tunedTrainingMSE
        );

        if (metrics.validationImprovement > 0.0) {
            ++tunedWins;
        } else if (metrics.validationImprovement < 0.0) {
            ++baselineWins;
        } else {
            ++equalResults;
        }
    }

    const double meanBaselineValidation =
        calculateMean(baselineValidation);

    const double meanTunedValidation =
        calculateMean(tunedValidation);

    const double meanValidationImprovement =
        meanBaselineValidation - meanTunedValidation;

    double aggregateReduction = 0.0;

    if (meanBaselineValidation > 0.0) {
        aggregateReduction =
            (meanValidationImprovement /
             meanBaselineValidation) * 100.0;
    }

    std::cout
        << "\n========== MULTI-SEED AGGREGATE RESULTS ==========\n\n";

    std::cout << "Number of runs: "
              << results.size() << "\n\n";

    std::cout << "Training MSE:\n";

    std::cout << "  Mean baseline MSE: "
              << calculateMean(baselineTraining) << '\n';

    std::cout << "  Mean tuned MSE: "
              << calculateMean(tunedTraining) << "\n\n";

    std::cout << "Validation MSE:\n";

    std::cout << "  Mean baseline MSE: "
              << meanBaselineValidation << '\n';

    std::cout << "  Mean tuned MSE: "
              << meanTunedValidation << '\n';

    std::cout << "  Mean baseline MSE standard deviation: "
              << calculateStandardDeviation(baselineValidation) << '\n';

    std::cout << "  Mean tuned MSE standard deviation: "
              << calculateStandardDeviation(tunedValidation) << '\n';

    std::cout << "  Aggregate improvement: "
              << meanValidationImprovement << '\n';

    std::cout << "  Aggregate reduction: "
              << aggregateReduction << "%\n";

    std::cout << "  Mean per-run reduction: "
              << calculateMean(validationReductions) << "%\n\n";

    std::cout << "Validation outcomes:\n";

    std::cout << "  Tuned parameters better: "
              << tunedWins << "/" << results.size() << '\n';

    std::cout << "  Baseline parameters better: "
              << baselineWins << "/" << results.size() << '\n';

    std::cout << "  Equal performance: "
              << equalResults << "/" << results.size() << "\n\n";

    std::cout
        << "==================================================\n";
}

} // namespace

int main(int argc, char* argv[]) {
    const std::string datasetPath =
        argc >= 2
            ? argv[1]
            : "data/datasets/positions.csv";

    if (argc > 2) {
        std::cerr
            << "Usage: validate_tuning [dataset.csv]\n";

        return 1;
    }

    std::cout << std::fixed << std::setprecision(10);

    std::cout
        << "========== KNIGHTFALL MULTI-SEED VALIDATION ==========\n";

    std::cout << "Dataset: " << datasetPath << '\n';

    std::cout << "Validation fraction: "
              << VALIDATION_FRACTION << '\n';

    std::cout << "Random seeds: ";

    for (std::size_t i = 0; i < RANDOM_SEEDS.size(); ++i) {
        std::cout << RANDOM_SEEDS[i];

        if (i + 1 < RANDOM_SEEDS.size()) {
            std::cout << ", ";
        }
    }

    std::cout << "\n\n";

    // --------------------------------------------------------
    // Load dataset once
    // --------------------------------------------------------

    const DatasetResult dataset =
        readDatasetCSV(datasetPath);

    if (!dataset.success()) {
        printErrors(dataset.errors);
        return 1;
    }

    std::cout << "Loaded positions: "
              << dataset.samples.size() << "\n\n";

    // --------------------------------------------------------
    // Execute independent validation runs
    // --------------------------------------------------------

    std::vector<RunMetrics> results;
    results.reserve(RANDOM_SEEDS.size());

    for (const std::uint64_t seed : RANDOM_SEEDS) {
        RunMetrics metrics;

        if (!executeValidationRun(
                dataset.samples,
                seed,
                metrics
            )) {
            std::cerr
                << "Validation failed for seed "
                << seed << ".\n";

            return 1;
        }

        printRunMetrics(metrics);
        results.push_back(metrics);
    }

    // --------------------------------------------------------
    // Aggregate results and parameter diagnostics
    // --------------------------------------------------------

    printAggregateResults(results);
    printParameterValues(results);
    printParameterStability(results);

    std::cout
        << "\nMulti-seed validation completed successfully.\n";

    return 0;
}
