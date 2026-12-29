#include "tuning/dataset.hpp"
#include "tuning/texel.hpp"

#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: evaluate_baseline <dataset.csv>\n";
        return 1;
    }

    const std::string datasetPath = argv[1];
    const knightfall::tuning::DatasetResult dataset =
        knightfall::tuning::readDatasetCSV(datasetPath);

    if (!dataset.success()) {
        std::cerr << "Dataset loading failed with "
                  << dataset.errors.size() << " error(s):\n";
        for (const std::string& error : dataset.errors) {
            std::cerr << "  - " << error << '\n';
        }
        return 2;
    }

    if (dataset.samples.empty()) {
        std::cerr << "Dataset contains no position samples.\n";
        return 3;
    }

    constexpr double k = 1.0;
    const knightfall::EvalParams defaultParams{};
    const knightfall::tuning::TexelLossResult result =
        knightfall::tuning::evaluateTexelDataset(
            dataset.samples, defaultParams, k);

    if (!result.success()) {
        std::cerr << "Texel evaluation failed with "
                  << result.errors.size() << " error(s):\n";
        for (const std::string& error : result.errors) {
            std::cerr << "  - " << error << '\n';
        }
        return 4;
    }

    std::cout << "Baseline Texel evaluation successful.\n"
              << "Dataset: " << datasetPath << '\n'
              << "Positions evaluated: " << result.sampleCount << '\n'
              << "K: " << k << '\n'
              << "Default evaluation parameters: yes\n"
              << std::fixed << std::setprecision(10)
              << "Baseline mean squared error: " << result.loss << '\n';

    return 0;
}
