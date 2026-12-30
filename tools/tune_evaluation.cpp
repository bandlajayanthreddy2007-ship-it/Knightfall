
#include "tuning/dataset.hpp"
#include "tuning/optimizer.hpp"

#include <iomanip>
#include <iostream>
#include <string>

namespace {

void printParameters(const knightfall::EvalParams& p) {
    std::cout << "\n========== OPTIMIZED EVALUATION PARAMETERS ==========\n";

    std::cout << "\nMaterial values:\n"
              << "pawnValue: " << p.pawnValue << '\n'
              << "knightValue: " << p.knightValue << '\n'
              << "bishopValue: " << p.bishopValue << '\n'
              << "rookValue: " << p.rookValue << '\n'
              << "queenValue: " << p.queenValue << '\n';

    std::cout << "\nPawn structure:\n"
              << "doubledPawnPenalty: " << p.doubledPawnPenalty << '\n'
              << "isolatedPawnPenalty: " << p.isolatedPawnPenalty << '\n'
              << "passedPawnRankBonus: " << p.passedPawnRankBonus << '\n';

    std::cout << "\nBishop evaluation:\n"
              << "bishopPairBonus: " << p.bishopPairBonus << '\n'
              << "badBishopPenalty: " << p.badBishopPenalty << '\n';

    std::cout << "\nRook evaluation:\n"
              << "openFileBonus: " << p.openFileBonus << '\n'
              << "semiOpenFileBonus: " << p.semiOpenFileBonus << '\n'
              << "rookSeventhRankBonus: " << p.rookSeventhRankBonus << '\n';

    std::cout << "\nMobility:\n"
              << "knightMobilityWeight: " << p.knightMobilityWeight << '\n'
              << "bishopMobilityWeight: " << p.bishopMobilityWeight << '\n'
              << "rookMobilityWeight: " << p.rookMobilityWeight << '\n'
              << "queenMobilityWeight: " << p.queenMobilityWeight << '\n';

    std::cout << "\nKnight outposts:\n"
              << "knightOutpostBonus: " << p.knightOutpostBonus << '\n';

    std::cout << "\nKing safety:\n"
              << "pawnShieldBonus: " << p.pawnShieldBonus << '\n'
              << "openKingFilePenalty: " << p.openKingFilePenalty << '\n'
              << "semiOpenKingFilePenalty: " << p.semiOpenKingFilePenalty << '\n'
              << "kingSidePlacementBonus: " << p.kingSidePlacementBonus << '\n';

    std::cout << "\nKing pressure:\n"
              << "pawnKingPressureWeight: " << p.pawnKingPressureWeight << '\n'
              << "knightKingPressureWeight: " << p.knightKingPressureWeight << '\n'
              << "bishopKingPressureWeight: " << p.bishopKingPressureWeight << '\n'
              << "rookKingPressureWeight: " << p.rookKingPressureWeight << '\n'
              << "queenKingPressureWeight: " << p.queenKingPressureWeight << '\n'
              << "kingKingPressureWeight: " << p.kingKingPressureWeight << '\n';

    std::cout << "\nPiece placement:\n"
              << "pawnAdvancementWeight: " << p.pawnAdvancementWeight << '\n'
              << "pawnCentralFileBonus: " << p.pawnCentralFileBonus << '\n'
              << "knightCentralizationWeight: " << p.knightCentralizationWeight << '\n'
              << "bishopCentralizationWeight: " << p.bishopCentralizationWeight << '\n'
              << "rookAdvancementWeight: " << p.rookAdvancementWeight << '\n'
              << "queenCentralizationWeight: " << p.queenCentralizationWeight << '\n';

    std::cout << "======================================================\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: tune_evaluation <dataset.csv>\n";
        return 1;
    }

    const std::string datasetPath = argv[1];

    const knightfall::tuning::DatasetResult dataset =
        knightfall::tuning::readDatasetCSV(datasetPath);

    if (!dataset.success()) {
        std::cerr << "Dataset loading failed:\n";

        for (const std::string& error : dataset.errors) {
            std::cerr << "  - " << error << '\n';
        }

        return 2;
    }

    if (dataset.samples.empty()) {
        std::cerr << "Dataset contains no position samples.\n";
        return 3;
    }

    knightfall::tuning::OptimizerOptions options;
    options.k = 1.0;
    options.maxPasses = 2;
    options.minimumStep = 1;
    options.maxEvaluations = 10000;

    const knightfall::EvalParams initialParams{};

    std::cout << "========== KNIGHTFALL EVALUATION TUNING ==========\n"
              << "Dataset: " << datasetPath << '\n'
              << "Positions: " << dataset.samples.size() << '\n'
              << "K: " << options.k << '\n'
              << "Maximum passes: " << options.maxPasses << '\n'
              << "Minimum step: " << options.minimumStep << '\n'
              << "Maximum evaluations: " << options.maxEvaluations << '\n';

    const knightfall::tuning::OptimizerResult result =
        knightfall::tuning::optimizeEvalParams(
            dataset.samples,
            initialParams,
            options
        );

    if (!result.success()) {
        std::cerr << "\nOptimization failed:\n";

        for (const std::string& error : result.errors) {
            std::cerr << "  - " << error << '\n';
        }

        return 4;
    }

    std::cout << std::fixed << std::setprecision(10);

    std::cout << "\n========== OPTIMIZATION RESULTS ==========\n"
              << "Initial loss: " << result.initialLoss << '\n'
              << "Final loss: " << result.finalLoss << '\n'
              << "Absolute improvement: "
              << result.initialLoss - result.finalLoss << '\n';

    if (result.initialLoss > 0.0) {
        const double improvement =
            (result.initialLoss - result.finalLoss) /
            result.initialLoss * 100.0;

        std::cout << "Relative improvement: "
                  << improvement << "%\n";
    }

    std::cout << "Evaluations: " << result.evaluations << '\n'
              << "Accepted changes: " << result.acceptedChanges << '\n';

    printParameters(result.params);

    return 0;
}
