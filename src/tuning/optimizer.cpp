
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
};

const std::vector<ParameterDescriptor>& parameters() {
    static const std::vector<ParameterDescriptor> descriptors = {
        {"pawnValue", &EvalParams::pawnValue, 20},
        {"knightValue", &EvalParams::knightValue, 20},
        {"bishopValue", &EvalParams::bishopValue, 20},
        {"rookValue", &EvalParams::rookValue, 20},
        {"queenValue", &EvalParams::queenValue, 20},

        {"pawnAdvancementWeight", &EvalParams::pawnAdvancementWeight, 2},
        {"pawnCentralFileBonus", &EvalParams::pawnCentralFileBonus, 2},
        {"knightCentralizationWeight", &EvalParams::knightCentralizationWeight, 2},
        {"bishopCentralizationWeight", &EvalParams::bishopCentralizationWeight, 2},
        {"rookAdvancementWeight", &EvalParams::rookAdvancementWeight, 2},
        {"queenCentralizationWeight", &EvalParams::queenCentralizationWeight, 2},

        {"doubledPawnPenalty", &EvalParams::doubledPawnPenalty, 2},
        {"isolatedPawnPenalty", &EvalParams::isolatedPawnPenalty, 2},
        {"passedPawnRankBonus", &EvalParams::passedPawnRankBonus, 2},

        {"bishopPairBonus", &EvalParams::bishopPairBonus, 2},
        {"badBishopPenalty", &EvalParams::badBishopPenalty, 2},

        {"openFileBonus", &EvalParams::openFileBonus, 2},
        {"semiOpenFileBonus", &EvalParams::semiOpenFileBonus, 2},
        {"rookSeventhRankBonus", &EvalParams::rookSeventhRankBonus, 2},

        {"knightMobilityWeight", &EvalParams::knightMobilityWeight, 2},
        {"bishopMobilityWeight", &EvalParams::bishopMobilityWeight, 2},
        {"rookMobilityWeight", &EvalParams::rookMobilityWeight, 2},
        {"queenMobilityWeight", &EvalParams::queenMobilityWeight, 2},

        {"knightOutpostBonus", &EvalParams::knightOutpostBonus, 2},

        {"pawnShieldBonus", &EvalParams::pawnShieldBonus, 2},
        {"openKingFilePenalty", &EvalParams::openKingFilePenalty, 2},
        {"semiOpenKingFilePenalty", &EvalParams::semiOpenKingFilePenalty, 2},
        {"kingSidePlacementBonus", &EvalParams::kingSidePlacementBonus, 2},

        {"pawnKingPressureWeight", &EvalParams::pawnKingPressureWeight, 2},
        {"knightKingPressureWeight", &EvalParams::knightKingPressureWeight, 2},
        {"bishopKingPressureWeight", &EvalParams::bishopKingPressureWeight, 2},
        {"rookKingPressureWeight", &EvalParams::rookKingPressureWeight, 2},
        {"queenKingPressureWeight", &EvalParams::queenKingPressureWeight, 2},
        {"kingKingPressureWeight", &EvalParams::kingKingPressureWeight, 2}
    };

    return descriptors;
}

bool validTarget(double target) {
    return target == 0.0 || target == 0.5 || target == 1.0;
}

bool validateInitialParams(
    const EvalParams& params,
    std::vector<std::string>& errors
) {
    for (const ParameterDescriptor& descriptor : parameters()) {
        if (params.*(descriptor.member) < 0) {
            errors.push_back(
                "Initial evaluation parameter '" +
                std::string(descriptor.name) +
                "' cannot be negative."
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
                "Empty FEN at dataset sample " + std::to_string(i) + "."
            );
            continue;
        }

        if (!validTarget(sample.target)) {
            errors.push_back(
                "Invalid target at dataset sample " + std::to_string(i) + "."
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

} // namespace

OptimizerResult optimizeEvalParams(
    const std::vector<PositionSample>& samples,
    const EvalParams& initialParams,
    const OptimizerOptions& options
) {
    OptimizerResult result;
    result.params = initialParams;

    if (!std::isfinite(options.k) || options.k <= 0.0) {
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

    if (!std::isfinite(result.initialLoss)) {
        result.errors.push_back(
            "Initial evaluation loss is not finite."
        );
        return result;
    }

    result.finalLoss = result.initialLoss;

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
                double bestLoss = result.finalLoss;

                // Try increasing the parameter.
                if (currentValue <=
                    std::numeric_limits<int>::max() - step) {

                    EvalParams candidate = result.params;
                    candidate.*(descriptor.member) = currentValue + step;

                    const double candidateLoss = calculateLoss(
                        prepared,
                        candidate,
                        options.k
                    );

                    ++result.evaluations;

                    if (std::isfinite(candidateLoss) &&
                        candidateLoss < bestLoss) {
                        bestLoss = candidateLoss;
                        bestParams = candidate;
                    }
                }

                if (result.evaluations >= options.maxEvaluations) {
                    break;
                }

                // Try decreasing the parameter.
                if (currentValue >= step) {
                    EvalParams candidate = result.params;
                    candidate.*(descriptor.member) = currentValue - step;

                    const double candidateLoss = calculateLoss(
                        prepared,
                        candidate,
                        options.k
                    );

                    ++result.evaluations;

                    if (std::isfinite(candidateLoss) &&
                        candidateLoss < bestLoss) {
                        bestLoss = candidateLoss;
                        bestParams = candidate;
                    }
                }

                if (bestLoss < result.finalLoss) {
                    result.params = bestParams;
                    result.finalLoss = bestLoss;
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
