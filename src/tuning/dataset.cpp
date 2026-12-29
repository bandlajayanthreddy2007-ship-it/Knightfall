
#include "tuning/dataset.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace knightfall::tuning {

namespace {

bool getTarget(const std::string& result, double& target) {
    if (result == "1-0") {
        target = 1.0;
        return true;
    }

    if (result == "1/2-1/2") {
        target = 0.5;
        return true;
    }

    if (result == "0-1") {
        target = 0.0;
        return true;
    }

    return false;
}

std::string escapeCSV(const std::string& value) {
    std::string escaped = "\"";

    for (const char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }

    escaped += '"';
    return escaped;
}

bool parseCSVRow(
    const std::string& line,
    std::vector<std::string>& fields
) {
    fields.clear();

    std::string field;
    bool insideQuotes = false;
    bool fieldStarted = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];

        if (insideQuotes) {
            if (character == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    insideQuotes = false;
                }
            } else {
                field += character;
            }
        } else if (character == ',' && !insideQuotes) {
            fields.push_back(field);
            field.clear();
            fieldStarted = false;
        } else if (character == '"' && !fieldStarted) {
            insideQuotes = true;
            fieldStarted = true;
        } else if (character == '"' || fieldStarted) {
            // A quote inside an unquoted field is malformed.
            if (character == '"') {
                return false;
            }
            field += character;
            fieldStarted = true;
        } else {
            field += character;
            fieldStarted = true;
        }
    }

    if (insideQuotes) {
        return false;
    }

    fields.push_back(field);
    return true;
}

bool parseSize(
    const std::string& value,
    std::size_t& parsed
) {
    if (value.empty()) {
        return false;
    }

    try {
        std::size_t consumed = 0;
        const unsigned long long number =
            std::stoull(value, &consumed);

        if (consumed != value.size()) {
            return false;
        }

        parsed = static_cast<std::size_t>(number);
        return static_cast<unsigned long long>(parsed) == number;
    } catch (...) {
        return false;
    }
}

bool parseTarget(const std::string& value, double& target) {
    try {
        std::size_t consumed = 0;
        target = std::stod(value, &consumed);

        if (consumed != value.size()) {
            return false;
        }

        return target == 0.0 || target == 0.5 || target == 1.0;
    } catch (...) {
        return false;
    }
}

} // namespace

DatasetResult extractPositionDataset(
    const ReplayResult& replay,
    bool includeInitialPosition
) {
    DatasetResult result;

    if (!replay.success()) {
        result.errors = replay.errors;
        return result;
    }

    for (std::size_t gameIndex = 0;
         gameIndex < replay.games.size();
         ++gameIndex) {

        const ReplayedGame& game = replay.games[gameIndex];

        if (game.result == "*") {
            ++result.skippedUnfinishedGames;
            continue;
        }

        double target = 0.5;

        if (!getTarget(game.result, target)) {
            result.errors.push_back(
                "Game " + std::to_string(gameIndex) +
                " has an unsupported result: " + game.result
            );
            continue;
        }

        if (includeInitialPosition) {
            if (game.initialFEN.empty()) {
                result.errors.push_back(
                    "Game " + std::to_string(gameIndex) +
                    " has an empty initial FEN."
                );
                continue;
            }

            result.samples.push_back({
                game.initialFEN,
                target,
                gameIndex,
                0
            });
        }

        for (std::size_t i = 0; i < game.positions.size(); ++i) {
            if (game.positions[i].empty()) {
                result.errors.push_back(
                    "Game " + std::to_string(gameIndex) +
                    " has an empty FEN at ply " +
                    std::to_string(i + 1) + "."
                );
                continue;
            }

            result.samples.push_back({
                game.positions[i],
                target,
                gameIndex,
                i + 1
            });
        }
    }

    if (!result.success()) {
        result.samples.clear();
    }

    return result;
}

bool writeDatasetCSV(
    const std::string& path,
    const std::vector<PositionSample>& samples,
    std::string* error
) {
    std::ofstream file(path);

    if (!file.is_open()) {
        if (error != nullptr) {
            *error = "Unable to open dataset file for writing: " + path;
        }
        return false;
    }

    file << "fen,target,game_index,ply\n";
    file << std::setprecision(17);

    for (const PositionSample& sample : samples) {
        if (sample.fen.empty()) {
            if (error != nullptr) {
                *error = "Cannot write a sample with an empty FEN.";
            }
            return false;
        }

        if (sample.target != 0.0 &&
            sample.target != 0.5 &&
            sample.target != 1.0) {
            if (error != nullptr) {
                *error = "Cannot write a sample with an invalid target.";
            }
            return false;
        }

        file << escapeCSV(sample.fen) << ','
             << sample.target << ','
             << sample.gameIndex << ','
             << sample.ply << '\n';

        if (!file) {
            if (error != nullptr) {
                *error = "Failed while writing dataset file: " + path;
            }
            return false;
        }
    }

    file.close();

    if (!file) {
        if (error != nullptr) {
            *error = "Failed to close dataset file: " + path;
        }
        return false;
    }

    return true;
}

DatasetResult readDatasetCSV(const std::string& path) {
    DatasetResult result;

    std::ifstream file(path);

    if (!file.is_open()) {
        result.errors.push_back(
            "Unable to open dataset file for reading: " + path
        );
        return result;
    }

    std::string line;

    if (!std::getline(file, line)) {
        result.errors.push_back("Dataset file is empty.");
        return result;
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    if (line != "fen,target,game_index,ply") {
        result.errors.push_back("Invalid dataset CSV header.");
        return result;
    }

    std::size_t lineNumber = 1;

    while (std::getline(file, line)) {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields;

        if (!parseCSVRow(line, fields) || fields.size() != 4) {
            result.errors.push_back(
                "Malformed CSV row at line " +
                std::to_string(lineNumber) + "."
            );
            continue;
        }

        PositionSample sample;

        sample.fen = std::move(fields[0]);

        if (sample.fen.empty()) {
            result.errors.push_back(
                "Empty FEN at line " + std::to_string(lineNumber) + "."
            );
            continue;
        }

        if (!parseTarget(fields[1], sample.target)) {
            result.errors.push_back(
                "Invalid target at line " + std::to_string(lineNumber) + "."
            );
            continue;
        }

        if (!parseSize(fields[2], sample.gameIndex)) {
            result.errors.push_back(
                "Invalid game index at line " +
                std::to_string(lineNumber) + "."
            );
            continue;
        }

        if (!parseSize(fields[3], sample.ply)) {
            result.errors.push_back(
                "Invalid ply at line " + std::to_string(lineNumber) + "."
            );
            continue;
        }

        result.samples.push_back(std::move(sample));
    }

    if (file.bad()) {
        result.errors.push_back("Error while reading dataset file.");
    }

    if (!result.success()) {
        result.samples.clear();
    }

    return result;
}

} // namespace knightfall::tuning