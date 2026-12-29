#include "tuning/dataset.hpp"
#include "tuning/pgn.hpp"
#include "tuning/replay.hpp"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace {

void printErrors(const std::string& stage,
                 const std::vector<std::string>& errors) {
    std::cerr << stage << " failed with " << errors.size()
              << " error(s):\n";
    for (const std::string& error : errors) {
        std::cerr << "  - " << error << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: build_dataset <input.pgn> <output.csv>\n";
        return 1;
    }

    const std::string inputPath = argv[1];
    const std::string outputPath = argv[2];

    std::cout << "Input PGN:  " << inputPath << '\n'
              << "Output CSV: " << outputPath << "\n\n";

    const knightfall::tuning::PGNParseResult parsed =
        knightfall::tuning::parsePGNFile(inputPath);

    if (!parsed.success()) {
        printErrors("PGN parsing", parsed.errors);
        return 2;
    }

    std::cout << "Games parsed: " << parsed.games.size() << '\n';

    const knightfall::tuning::ReplayResult replayed =
        knightfall::tuning::replayPGNGames(parsed);

    if (!replayed.success()) {
        printErrors("PGN replay", replayed.errors);
        std::cerr << "Successfully replayed games before failure: "
                  << replayed.games.size() << '\n';
        return 3;
    }

    std::cout << "Games replayed: " << replayed.games.size() << '\n';

    const knightfall::tuning::DatasetResult dataset =
        knightfall::tuning::extractPositionDataset(replayed, true);

    if (!dataset.success()) {
        printErrors("Dataset extraction", dataset.errors);
        return 4;
    }

    if (dataset.samples.empty()) {
        std::cerr << "Dataset extraction produced no positions.\n";
        return 5;
    }

    std::string writeError;
    if (!knightfall::tuning::writeDatasetCSV(
            outputPath, dataset.samples, &writeError)) {
        std::cerr << "Unable to write dataset CSV: " << writeError << '\n';
        return 6;
    }

    std::cout << "\nDataset build successful.\n"
              << "Positions written: " << dataset.samples.size() << '\n'
              << "Unfinished games skipped: "
              << dataset.skippedUnfinishedGames << '\n'
              << "CSV written to: " << outputPath << '\n';

    return 0;
}
