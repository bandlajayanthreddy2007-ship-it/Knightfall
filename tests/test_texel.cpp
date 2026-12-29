
#include "tuning/texel.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace knightfall::tuning;

namespace {

bool approximatelyEqual(
    double a,
    double b,
    double tolerance = 1e-9
) {
    return std::abs(a - b) < tolerance;
}

void testEqualPositionPredictsDraw() {
    const double prediction = predictWhiteScore(0.0);

    assert(approximatelyEqual(prediction, 0.5));
}

void testPositiveScoreFavoursWhite() {
    const double prediction = predictWhiteScore(200.0);

    assert(prediction > 0.5);
    assert(prediction < 1.0);
}

void testNegativeScoreFavoursBlack() {
    const double prediction = predictWhiteScore(-200.0);

    assert(prediction < 0.5);
    assert(prediction > 0.0);
}

void testLogisticSymmetry() {
    const double positive = predictWhiteScore(250.0);
    const double negative = predictWhiteScore(-250.0);

    assert(approximatelyEqual(positive + negative, 1.0));
}

void testScalingConstantChangesPrediction() {
    const double lowK = predictWhiteScore(200.0, 0.5);
    const double highK = predictWhiteScore(200.0, 2.0);

    assert(highK > lowK);
    assert(lowK > 0.5);
}

void testExtremeScoresRemainFinite() {
    const double positive = predictWhiteScore(1'000'000.0);
    const double negative = predictWhiteScore(-1'000'000.0);

    assert(std::isfinite(positive));
    assert(std::isfinite(negative));

    assert(approximatelyEqual(positive, 1.0));
    assert(approximatelyEqual(negative, 0.0));
}

void testInvalidScalingConstant() {
    assert(std::isnan(predictWhiteScore(100.0, 0.0)));
    assert(std::isnan(predictWhiteScore(100.0, -1.0)));
    assert(std::isnan(predictWhiteScore(100.0,
        std::numeric_limits<double>::infinity())));
}

void testPerfectDrawLoss() {
    const std::vector<TexelObservation> observations = {
        {0.0, 0.5},
        {0.0, 0.5},
        {0.0, 0.5}
    };

    const TexelLossResult result =
        calculateTexelLoss(observations);

    assert(result.success());
    assert(result.sampleCount == 3);
    assert(approximatelyEqual(result.loss, 0.0));
}

void testLossIncreasesWithIncorrectPredictions() {
    const std::vector<TexelObservation> perfect = {
        {0.0, 0.5}
    };

    const std::vector<TexelObservation> incorrect = {
        {500.0, 0.0}
    };

    const TexelLossResult perfectResult =
        calculateTexelLoss(perfect);

    const TexelLossResult incorrectResult =
        calculateTexelLoss(incorrect);

    assert(perfectResult.success());
    assert(incorrectResult.success());
    assert(incorrectResult.loss > perfectResult.loss);
}

void testLossIsMeanSquaredError() {
    const std::vector<TexelObservation> observations = {
        {0.0, 0.5},
        {200.0, 1.0}
    };

    const double prediction = predictWhiteScore(200.0);

    const double expected =
        (0.0 + (prediction - 1.0) * (prediction - 1.0)) / 2.0;

    const TexelLossResult result =
        calculateTexelLoss(observations);

    assert(result.success());
    assert(result.sampleCount == 2);
    assert(approximatelyEqual(result.loss, expected));
}

void testInvalidTargetIsRejected() {
    const std::vector<TexelObservation> observations = {
        {100.0, 0.7}
    };

    const TexelLossResult result =
        calculateTexelLoss(observations);

    assert(!result.success());
    assert(!result.errors.empty());
}

void testEmptyObservationsAreRejected() {
    const TexelLossResult result =
        calculateTexelLoss({});

    assert(!result.success());
    assert(result.sampleCount == 0);
}

void testNonFiniteScoreIsRejected() {
    const std::vector<TexelObservation> observations = {
        {std::numeric_limits<double>::quiet_NaN(), 0.5}
    };

    const TexelLossResult result =
        calculateTexelLoss(observations);

    assert(!result.success());
}

void testEvaluateActualDataset() {
    const std::vector<PositionSample> samples = {
        {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            0.5, 0, 0
        },
        {
            "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
            0.5, 0, 2
        }
    };

    const TexelLossResult result =
        evaluateTexelDataset(samples);

    assert(result.success());
    assert(result.sampleCount == 2);
    assert(std::isfinite(result.loss));
    assert(result.loss >= 0.0);
}

void testInvalidFENIsRejected() {
    const std::vector<PositionSample> samples = {
        {"this is not a valid FEN", 0.5, 0, 0}
    };

    const TexelLossResult result =
        evaluateTexelDataset(samples);

    assert(!result.success());
    assert(result.sampleCount == 0);
}

void testInvalidDatasetTargetIsRejected() {
    const std::vector<PositionSample> samples = {
        {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            0.7, 0, 0
        }
    };

    const TexelLossResult result =
        evaluateTexelDataset(samples);

    assert(!result.success());
}

void testEmptyDatasetIsRejected() {
    const TexelLossResult result =
        evaluateTexelDataset({});

    assert(!result.success());
}

} // namespace

int main() {
    testEqualPositionPredictsDraw();
    testPositiveScoreFavoursWhite();
    testNegativeScoreFavoursBlack();
    testLogisticSymmetry();
    testScalingConstantChangesPrediction();
    testExtremeScoresRemainFinite();
    testInvalidScalingConstant();
    testPerfectDrawLoss();
    testLossIncreasesWithIncorrectPredictions();
    testLossIsMeanSquaredError();
    testInvalidTargetIsRejected();
    testEmptyObservationsAreRejected();
    testNonFiniteScoreIsRejected();
    testEvaluateActualDataset();
    testInvalidFENIsRejected();
    testInvalidDatasetTargetIsRejected();
    testEmptyDatasetIsRejected();

    std::cout << "All Texel loss tests passed!\n";
    return 0;
}
