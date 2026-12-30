#include "tuning/optimizer.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace knightfall;
using namespace knightfall::tuning;

namespace {

bool approximatelyEqual(double a, double b, double tolerance = 1e-9) {
    return std::abs(a - b) < tolerance;
}

void testOptimizerPreservesParametersOnInvalidInput() {
    OptimizerOptions options;
    options.k = 0.0;

    const EvalParams initial;
    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        initial,
        options
    );

    assert(!result.success());
    assert(result.params.pawnValue == initial.pawnValue);
}

void testEmptyDatasetIsRejected() {
    const OptimizerResult result = optimizeEvalParams({});

    assert(!result.success());
    assert(!result.errors.empty());
}

void testInvalidFENIsRejected() {
    const OptimizerResult result = optimizeEvalParams({
        {"invalid FEN", 0.5, 0, 0}
    });

    assert(!result.success());
    assert(!result.errors.empty());
}

void testInvalidTargetIsRejected() {
    const OptimizerResult result = optimizeEvalParams({
        {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            0.7, 0, 0
        }
    });

    assert(!result.success());
    assert(!result.errors.empty());
}

void testEvaluationCountLimit() {
    OptimizerOptions options;
    options.maxEvaluations = 5;
    options.maxPasses = 10;

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                1.0, 0, 0
            }
        },
        EvalParams{},
        options
    );

    assert(result.success());
    assert(result.evaluations <= options.maxEvaluations);
}

void testLossDoesNotIncrease() {
    OptimizerOptions options;
    options.maxPasses = 1;
    options.maxEvaluations = 100;
    options.regularizationStrength = 0.0;

    const std::vector<PositionSample> samples = {
        {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            1.0, 0, 0
        },
        {
            "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
            0.0, 1, 1
        },
        {
            "4k3/8/8/8/8/8/8/4K3 w - - 0 1",
            0.5, 2, 0
        }
    };

    const OptimizerResult result = optimizeEvalParams(
        samples,
        EvalParams{},
        options
    );

    assert(result.success());
    assert(std::isfinite(result.initialLoss));
    assert(std::isfinite(result.finalLoss));
    assert(result.finalLoss <= result.initialLoss + 1e-12);
}

void testZeroPassesPreservesInitialParameters() {
    OptimizerOptions options;
    options.maxPasses = 0;

    const EvalParams initial;
    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        initial,
        options
    );

    assert(result.success());
    assert(result.params.pawnValue == initial.pawnValue);
    assert(result.params.knightValue == initial.knightValue);
    assert(result.params.bishopValue == initial.bishopValue);
    assert(result.params.rookValue == initial.rookValue);
    assert(result.params.queenValue == initial.queenValue);

    assert(approximatelyEqual(result.initialLoss, result.finalLoss));
    assert(approximatelyEqual(
        result.initialObjective,
        result.finalObjective
    ));

    assert(result.evaluations == 0);
}

void testInvalidMinimumStepIsRejected() {
    OptimizerOptions options;
    options.minimumStep = 0;

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        EvalParams{},
        options
    );

    assert(!result.success());
}

void testZeroEvaluationBudgetIsRejected() {
    OptimizerOptions options;
    options.maxEvaluations = 0;

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        EvalParams{},
        options
    );

    assert(!result.success());
}

void testMaterialValuesRemainFixed() {
    OptimizerOptions options;
    options.maxPasses = 2;
    options.maxEvaluations = 100;

    const EvalParams initial;

    const std::vector<PositionSample> samples = {
        {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            1.0, 0, 0
        },
        {
            "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
            0.0, 1, 1
        }
    };

    const OptimizerResult result = optimizeEvalParams(
        samples,
        initial,
        options
    );

    assert(result.success());

    assert(result.params.pawnValue == initial.pawnValue);
    assert(result.params.knightValue == initial.knightValue);
    assert(result.params.bishopValue == initial.bishopValue);
    assert(result.params.rookValue == initial.rookValue);
    assert(result.params.queenValue == initial.queenValue);
}

void testInitialParameterOutsideBoundsIsRejected() {
    EvalParams initial;
    initial.knightMobilityWeight = 100;

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        initial
    );

    assert(!result.success());
    assert(!result.errors.empty());
}

void testInvalidRegularizationStrengthIsRejected() {
    OptimizerOptions options;
    options.regularizationStrength = -0.1;

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        EvalParams{},
        options
    );

    assert(!result.success());
}

void testNonFiniteRegularizationStrengthIsRejected() {
    OptimizerOptions options;
    options.regularizationStrength =
        std::numeric_limits<double>::infinity();

    const OptimizerResult result = optimizeEvalParams(
        {
            {
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                0.5, 0, 0
            }
        },
        EvalParams{},
        options
    );

    assert(!result.success());
}

} // namespace

int main() {
    testOptimizerPreservesParametersOnInvalidInput();
    testEmptyDatasetIsRejected();
    testInvalidFENIsRejected();
    testInvalidTargetIsRejected();
    testEvaluationCountLimit();
    testLossDoesNotIncrease();
    testZeroPassesPreservesInitialParameters();
    testInvalidMinimumStepIsRejected();
    testZeroEvaluationBudgetIsRejected();

    testMaterialValuesRemainFixed();
    testInitialParameterOutsideBoundsIsRejected();
    testInvalidRegularizationStrengthIsRejected();
    testNonFiniteRegularizationStrengthIsRejected();

    std::cout << "All optimizer tests passed!\n";
    return 0;
}