
#include "tuning/optimizer.hpp"

#include "core/evaluation.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "tuning/texel.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace knightfall::tuning {

namespace {

struct PreparedSample {
    Position position;
    double target = 0.5;
};

struct ParameterDescriptor {
    const char* name;
    int EvalParams::*member;
    int initialStep;
    int minimum;
    int maximum;
};

const std::vector<ParameterDescriptor>& parameters() {
    static const std::vector<ParameterDescriptor> descriptors = {
        {"pawnAdvancementWeight",
         &EvalParams::pawnAdvancementWeight, 2, 0, 20},

        {"pawnCentralFileBonus",
         &EvalParams::pawnCentralFileBonus, 2, 0, 30},

        {"knightCentralizationWeight",
         &EvalParams::knightCentralizationWeight, 2, 0, 20},

        {"bishopCentralizationWeight",
         &EvalParams::bishopCentralizationWeight, 2, 0, 15},

        {"rookAdvancementWeight",
         &EvalParams::rookAdvancementWeight, 2, 0, 15},

        {"queenCentralizationWeight",
         &EvalParams::queenCentralizationWeight, 2, 0, 10},

        {"doubledPawnPenalty",
         &EvalParams::doubledPawnPenalty, 2, 0, 40},

        {"isolatedPawnPenalty",
         &EvalParams::isolatedPawnPenalty, 2, 0, 40},

        {"passedPawnRankBonus",
         &EvalParams::passedPawnRankBonus, 2, 0, 40},

        {"bishopPairBonus",
         &EvalParams::bishopPairBonus, 2, 0, 60},

        {"badBishopPenalty",
         &EvalParams::badBishopPenalty, 2, 0, 30},

        {"openFileBonus",
         &EvalParams::openFileBonus, 2, 0, 60},

        {"semiOpenFileBonus",
         &EvalParams::semiOpenFileBonus, 2, 0, 40},

        {"rookSeventhRankBonus",
         &EvalParams::rookSeventhRankBonus, 2, 0, 60},

        {"knightMobilityWeight",
         &EvalParams::knightMobilityWeight, 2, 0, 12},

        {"bishopMobilityWeight",
         &EvalParams::bishopMobilityWeight, 2, 0, 12},

        {"rookMobilityWeight",
         &EvalParams::rookMobilityWeight, 2, 0, 12},

        {"queenMobilityWeight",
         &EvalParams::queenMobilityWeight, 2, 0, 12},

        {"knightOutpostBonus",
         &EvalParams::knightOutpostBonus, 2, 0, 60},

        {"pawnShieldBonus",
         &EvalParams::pawnShieldBonus, 2, 0, 40},

        {"openKingFilePenalty",
         &EvalParams::openKingFilePenalty, 2, 0, 60},

        {"semiOpenKingFilePenalty",
         &EvalParams::semiOpenKingFilePenalty, 2, 0, 40},

        {"kingSidePlacementBonus",
         &EvalParams::kingSidePlacementBonus, 2, 0, 40},

        {"pawnKingPressureWeight",
         &EvalParams::pawnKingPressureWeight, 2, 0, 12},

        {"knightKingPressureWeight",
         &EvalParams::knightKingPressureWeight, 2, 0, 20},

        {"bishopKingPressureWeight",
         &EvalParams::bishopKingPressureWeight, 2, 0, 20},

        {"rookKingPressureWeight",
         &EvalParams::rookKingPressureWeight, 2, 0, 20},

        {"queenKingPressureWeight",
         &EvalParams::queenKingPressureWeight, 2, 0, 30},

        {"kingKingPressureWeight",
         &EvalParams::kingKingPressureWeight, 2, 0, 12}
    };

    return descriptors;
}

bool validTarget(double target) {
    return target == 0.0 || target == 0.5 || target == 1.0;
}

bool validK(double k) {
    return std::isfinite(k) && k > 0.0;
}

bool validateInitialParams(
    const EvalParams& params,
    std::vector<std::string>& errors
) {
    // Material values are fixed during positional optimization,
    // but they must still be valid.
    if (params.pawnValue < 0 ||
        params.knightValue < 0 ||
        params.bishopValue < 0 ||
        params.rookValue < 0 ||
        params.queenValue < 0) {
        errors.push_back("Material values cannot be negative.");
    }

    for (const ParameterDescriptor& descriptor : parameters()) {
        const int value = params.*(descriptor.member);

        if (value < descriptor.minimum ||
            value > descriptor.maximum) {
            errors.push_back(
                "Initial parameter '" +
                std::string(descriptor.name) +
                "' is outside its permitted bounds."
            );
        }
    }

    return errors.empty();
}

bool prepareSamples(
    const std::vector<PositionSample>& samples,
    std::vector<PreparedSample>& prepared,
    std::vector<std::string>& errors
) {
    if (samples.empty()) {
        errors.push_back("Cannot optimize an empty dataset.");
        return false;
    }

    prepared.reserve(samples.size());

    for (std::size_t i = 0; i < samples.size(); ++i) {
        const PositionSample& sample = samples[i];

        if (sample.fen.empty()) {
            errors.push_back(
                "Empty FEN at dataset sample " +
                std::to_string(i) + "."
            );
            continue;
        }

        if (!validTarget(sample.target)) {
            errors.push_back(
                "Invalid target at dataset sample " +
                std::to_string(i) + "."
            );
            continue;
        }

        PreparedSample item;

        if (!parseFEN(sample.fen, item.position)) {
            errors.push_back(
                "Unable to parse FEN at dataset sample " +
                std::to_string(i) + "."
            );
            continue;
        }

        item.target = sample.target;
        prepared.push_back(std::move(item));
    }

    return errors.empty();
}

double calculateLoss(
    const std::vector<PreparedSample>& samples,
    const EvalParams& params,
    double k
) {
    double squaredErrorSum = 0.0;

    for (const PreparedSample& sample : samples) {
        const double whiteScore = static_cast<double>(
            evaluatePosition(sample.position, params)
        );

        const double prediction = predictWhiteScore(whiteScore, k);
        const double difference = prediction - sample.target;

        squaredErrorSum += difference * difference;
    }

    return squaredErrorSum / static_cast<double>(samples.size());
}

double calculateRegularization(
    const EvalParams& params,
    const EvalParams& reference,
    double strength
) {
    if (strength == 0.0) {
        return 0.0;
    }

    double penaltySum = 0.0;

    for (const ParameterDescriptor& descriptor : parameters()) {
        const double value =
            static_cast<double>(params.*(descriptor.member));

        const double referenceValue =
            static_cast<double>(reference.*(descriptor.member));

        const double scale = std::max(10.0, std::abs(referenceValue));

        const double normalizedDifference =
            (value - referenceValue) / scale;

        penaltySum +=
            normalizedDifference * normalizedDifference;
    }

    return strength *
        penaltySum / static_cast<double>(parameters().size());
}

double calculateObjective(
    const std::vector<PreparedSample>& samples,
    const EvalParams& params,
    const EvalParams& reference,
    double k,
    double regularizationStrength
) {
    return calculateLoss(samples, params, k)
         + calculateRegularization(
               params,
               reference,
               regularizationStrength
           );
}

} // namespace

OptimizerResult optimizeEvalParams(
    const std::vector<PositionSample>& samples,
    const EvalParams& initialParams,
    const OptimizerOptions& options
) {
    OptimizerResult result;
    result.params = initialParams;

    if (!validK(options.k)) {
        result.errors.push_back(
            "Optimizer K must be finite and positive."
        );
        return result;
    }

    if (options.minimumStep < 1) {
        result.errors.push_back(
            "Optimizer minimumStep must be at least 1."
        );
        return result;
    }

    if (options.maxEvaluations == 0) {
        result.errors.push_back(
            "Optimizer maxEvaluations must be greater than zero."
        );
        return result;
    }

    if (!std::isfinite(options.regularizationStrength) ||
        options.regularizationStrength < 0.0) {
        result.errors.push_back(
            "Regularization strength must be finite and nonnegative."
        );
        return result;
    }

    if (!validateInitialParams(initialParams, result.errors)) {
        return result;
    }

    std::vector<PreparedSample> prepared;

    if (!prepareSamples(samples, prepared, result.errors)) {
        return result;
    }

    result.initialLoss = calculateLoss(
        prepared,
        result.params,
        options.k
    );

    result.initialObjective = calculateObjective(
        prepared,
        result.params,
        initialParams,
        options.k,
        options.regularizationStrength
    );

    if (!std::isfinite(result.initialLoss) ||
        !std::isfinite(result.initialObjective)) {
        result.errors.push_back(
            "Initial evaluation objective is not finite."
        );
        return result;
    }

    result.finalLoss = result.initialLoss;
    result.finalObjective = result.initialObjective;

    for (std::size_t pass = 0;
         pass < options.maxPasses &&
         result.evaluations < options.maxEvaluations;
         ++pass) {

        bool passImproved = false;

        for (const ParameterDescriptor& descriptor : parameters()) {
            if (result.evaluations >= options.maxEvaluations) {
                break;
            }

            int step = descriptor.initialStep;

            while (step >= options.minimumStep &&
                   result.evaluations < options.maxEvaluations) {

                const int currentValue =
                    result.params.*(descriptor.member);

                EvalParams bestParams = result.params;
                double bestObjective = result.finalObjective;
                double bestLoss = result.finalLoss;

                // Try increasing the parameter within its bounds.
                if (currentValue <= descriptor.maximum - step) {
                    EvalParams candidate = result.params;
                    candidate.*(descriptor.member) = currentValue + step;

                    const double candidateLoss = calculateLoss(
                        prepared,
                        candidate,
                        options.k
                    );

                    const double candidateObjective =
                        candidateLoss + calculateRegularization(
                            candidate,
                            initialParams,
                            options.regularizationStrength
                        );

                    ++result.evaluations;

                    if (std::isfinite(candidateObjective) &&
                        candidateObjective < bestObjective) {
                        bestObjective = candidateObjective;
                        bestLoss = candidateLoss;
                        bestParams = candidate;
                    }
                }

                if (result.evaluations >= options.maxEvaluations) {
                    break;
                }

                // Try decreasing the parameter within its bounds.
                if (currentValue >= descriptor.minimum + step) {
                    EvalParams candidate = result.params;
                    candidate.*(descriptor.member) = currentValue - step;

                    const double candidateLoss = calculateLoss(
                        prepared,
                        candidate,
                        options.k
                    );

                    const double candidateObjective =
                        candidateLoss + calculateRegularization(
                            candidate,
                            initialParams,
                            options.regularizationStrength
                        );

                    ++result.evaluations;

                    if (std::isfinite(candidateObjective) &&
                        candidateObjective < bestObjective) {
                        bestObjective = candidateObjective;
                        bestLoss = candidateLoss;
                        bestParams = candidate;
                    }
                }

                if (bestObjective < result.finalObjective) {
                    result.params = bestParams;
                    result.finalLoss = bestLoss;
                    result.finalObjective = bestObjective;

                    ++result.acceptedChanges;
                    passImproved = true;
                } else {
                    step /= 2;
                }
            }
        }

        if (!passImproved) {
            break;
        }
    }

    return result;
}

} // namespace knightfall::tuning
