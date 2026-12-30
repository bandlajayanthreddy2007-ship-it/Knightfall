
#include "tuning/dataset.hpp"
#include "tuning/pgn.hpp"
#include "tuning/replay.hpp"

#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

struct BuildStatistics {
    std::size_t filesProcessed = 0;
    std::size_t filesWithParseErrors = 0;
    std::size_t gamesParsed = 0;
    std::size_t gamesAccepted = 0;
    std::size_t replayFailures = 0;
    std::size_t unfinishedGames = 0;
    std::size_t zeroMoveGames = 0;
    std::size_t unsupportedResults = 0;
    std::size_t duplicates = 0;
};

bool isSupportedResult(const std::string& result) {
    return result == "1-0" ||
           result == "0-1" ||
           result == "1/2-1/2";
}

std::string makeGameSignature(
    const knightfall::tuning::ReplayedGame& game
) {
    std::string signature = game.initialFEN;
    signature += '\n';
    signature += game.result;
    signature += '\n';

    for (const std::string& position : game.positions) {
        signature += position;
        signature += '\n';
    }

    return signature;
}

void printErrors(
    const std::string& stage,
    const std::string& source,
    const std::vector<std::string>& errors
) {
    if (errors.empty()) {
        return;
    }

    std::cerr << "\n" << stage << " errors in " << source
              << " (" << errors.size() << "):\n";

    for (const std::string& error : errors) {
        std::cerr << "  - " << error << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr
            << "Usage: build_dataset <input1.pgn> "
            << "[input2.pgn ...] <output.csv>\n";
        return 1;
    }

    const std::string outputPath = argv[argc - 1];

    // Never overwrite an existing dataset.
    {
        std::ifstream existingFile(outputPath);

        if (existingFile.good()) {
            std::cerr << "Output file already exists: "
                      << outputPath << '\n'
                      << "Choose a new output path to avoid "
                      << "overwriting existing data.\n";
            return 2;
        }
    }

    BuildStatistics stats;

    knightfall::tuning::ReplayResult acceptedReplay;

    std::unordered_set<std::string> seenGames;

    std::cout << "Output CSV: " << outputPath << '\n'
              << "Input files: " << (argc - 2) << "\n\n";

    for (int argument = 1; argument < argc - 1; ++argument) {
        const std::string inputPath = argv[argument];

        std::cout << "========================================\n"
                  << "Processing: " << inputPath << '\n'
                  << "========================================\n";

        const knightfall::tuning::PGNParseResult parsed =
            knightfall::tuning::parsePGNFile(inputPath);

        ++stats.filesProcessed;
        stats.gamesParsed += parsed.games.size();

        if (!parsed.errors.empty()) {
            ++stats.filesWithParseErrors;

            printErrors(
                "PGN parsing",
                inputPath,
                parsed.errors
            );
        }

        if (parsed.games.empty()) {
            std::cout << "No usable games parsed from this file.\n";
            continue;
        }

        std::size_t fileAccepted = 0;
        std::size_t fileRejected = 0;

        for (std::size_t gameIndex = 0;
             gameIndex < parsed.games.size();
             ++gameIndex) {

            const knightfall::tuning::PGNGame& game =
                parsed.games[gameIndex];

            knightfall::tuning::ReplayedGame replayed;
            std::string replayError;

            if (!knightfall::tuning::replayPGNGame(
                    game,
                    replayed,
                    &replayError)) {

                ++stats.replayFailures;
                ++fileRejected;

                std::cerr << "Rejected game " << (gameIndex + 1)
                          << " in " << inputPath
                          << ": " << replayError << '\n';

                continue;
            }

            if (replayed.positions.empty()) {
                ++stats.zeroMoveGames;
                ++fileRejected;

                std::cout << "Rejected game " << (gameIndex + 1)
                          << ": zero moves.\n";

                continue;
            }

            if (replayed.result == "*") {
                ++stats.unfinishedGames;
                ++fileRejected;

                continue;
            }

            if (!isSupportedResult(replayed.result)) {
                ++stats.unsupportedResults;
                ++fileRejected;

                std::cerr << "Rejected game " << (gameIndex + 1)
                          << ": unsupported result '"
                          << replayed.result << "'.\n";

                continue;
            }

            const std::string signature =
                makeGameSignature(replayed);

            if (!seenGames.insert(signature).second) {
                ++stats.duplicates;
                ++fileRejected;

                continue;
            }

            acceptedReplay.games.push_back(std::move(replayed));

            ++stats.gamesAccepted;
            ++fileAccepted;
        }

        std::cout << "\nFile summary:\n"
                  << "  Parsed games:   " << parsed.games.size() << '\n'
                  << "  Accepted games: " << fileAccepted << '\n'
                  << "  Rejected games: " << fileRejected << '\n';
    }

    if (acceptedReplay.games.empty()) {
        std::cerr << "\nNo eligible games were found. "
                  << "Dataset was not created.\n";
        return 3;
    }

    // Only accepted games enter extraction. Their vector indices
    // therefore become contiguous game indices in the resulting CSV.
    const knightfall::tuning::DatasetResult dataset =
        knightfall::tuning::extractPositionDataset(
            acceptedReplay,
            true
        );

    if (!dataset.success()) {
        printErrors(
            "Dataset extraction",
            outputPath,
            dataset.errors
        );

        return 4;
    }

    if (dataset.samples.empty()) {
        std::cerr << "Dataset extraction produced no positions.\n";
        return 5;
    }

    std::string writeError;

    if (!knightfall::tuning::writeDatasetCSV(
            outputPath,
            dataset.samples,
            &writeError)) {

        std::cerr << "Unable to write dataset CSV: "
                  << writeError << '\n';

        return 6;
    }

    std::cout << "\n========================================\n"
              << "DATASET BUILD SUMMARY\n"
              << "========================================\n"
              << "Files processed:       " << stats.filesProcessed << '\n'
              << "Files with parse errors: "
              << stats.filesWithParseErrors << '\n'
              << "Games parsed:          " << stats.gamesParsed << '\n'
              << "Games accepted:        " << stats.gamesAccepted << '\n'
              << "Replay failures:       " << stats.replayFailures << '\n'
              << "Unfinished games:      " << stats.unfinishedGames << '\n'
              << "Zero-move games:       " << stats.zeroMoveGames << '\n'
              << "Unsupported results:   " << stats.unsupportedResults << '\n'
              << "Duplicate games:       " << stats.duplicates << '\n'
              << "Positions written:     " << dataset.samples.size() << '\n'
              << "Output:                " << outputPath << '\n'
              << "========================================\n";

    return 0;
}
