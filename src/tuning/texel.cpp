
#include "tuning/texel.hpp"

#include "core/evaluation.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace knightfall::tuning {

namespace {

constexpr double LOGISTIC_SCALE =
    2.30258509299404568402 / 400.0; // ln(10) / 400

bool isValidTarget(double target) {
    return target == 0.0 || target == 0.5 || target == 1.0;
}

bool isValidK(double k) {
    return std::isfinite(k) && k > 0.0;
}

} // namespace

double predictWhiteScore(double whiteScore, double k) {
    if (!std::isfinite(whiteScore) || !isValidK(k)) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    const double exponent = LOGISTIC_SCALE * k * whiteScore;

    // Numerically stable logistic function.
    if (exponent >= 0.0) {
        return 1.0 / (1.0 + std::exp(-exponent));
    }

    const double expValue = std::exp(exponent);
    return expValue / (1.0 + expValue);
}

TexelLossResult calculateTexelLoss(
    const std::vector<TexelObservation>& observations,
    double k
) {
    TexelLossResult result;

    if (!isValidK(k)) {
        result.errors.push_back(
            "Texel scaling constant K must be finite and positive."
        );
        return result;
    }

    if (observations.empty()) {
        result.errors.push_back(
            "Cannot calculate Texel loss for an empty observation set."
        );
        return result;
    }

    double squaredErrorSum = 0.0;

    for (std::size_t i = 0; i < observations.size(); ++i) {
        const TexelObservation& observation = observations[i];

        if (!std::isfinite(observation.whiteScore)) {
            result.errors.push_back(
                "Non-finite evaluation score at observation " +
                std::to_string(i) + "."
            );
            continue;
        }

        if (!isValidTarget(observation.target)) {
            result.errors.push_back(
                "Invalid target at observation " +
                std::to_string(i) + "."
            );
            continue;
        }

        const double prediction =
            predictWhiteScore(observation.whiteScore, k);

        const double difference =
            prediction - observation.target;

        squaredErrorSum += difference * difference;
    }

    if (!result.success()) {
        return result;
    }

    result.sampleCount = observations.size();
    result.loss =
        squaredErrorSum / static_cast<double>(observations.size());

    return result;
}

TexelLossResult evaluateTexelDataset(
    const std::vector<PositionSample>& samples,
    const EvalParams& params,
    double k
) {
    TexelLossResult result;

    if (!isValidK(k)) {
        result.errors.push_back(
            "Texel scaling constant K must be finite and positive."
        );
        return result;
    }

    if (samples.empty()) {
        result.errors.push_back(
            "Cannot evaluate an empty position dataset."
        );
        return result;
    }

    std::vector<TexelObservation> observations;
    observations.reserve(samples.size());

    for (std::size_t i = 0; i < samples.size(); ++i) {
        const PositionSample& sample = samples[i];

        if (sample.fen.empty()) {
            result.errors.push_back(
                "Empty FEN at dataset sample " + std::to_string(i) + "."
            );
            continue;
        }

        if (!isValidTarget(sample.target)) {
            result.errors.push_back(
                "Invalid target at dataset sample " + std::to_string(i) + "."
            );
            continue;
        }

        Position position;

        if (!parseFEN(sample.fen, position)) {
            result.errors.push_back(
                "Unable to parse FEN at dataset sample " +
                std::to_string(i) + "."
            );
            continue;
        }

        // evaluatePosition() returns a White-relative score.
        const int whiteScore = evaluatePosition(position, params);

        observations.push_back({
            static_cast<double>(whiteScore),
            sample.target
        });
    }

    if (!result.success()) {
        return result;
    }

    return calculateTexelLoss(observations, k);
}

} // namespace knightfall::tuning
