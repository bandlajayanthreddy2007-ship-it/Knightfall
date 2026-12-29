#pragma once

#include <map>
#include <string>
#include <vector>

namespace knightfall::tuning {

struct PGNGame {
    std::map<std::string, std::string> headers;
    std::vector<std::string> moves;
    std::string result = "*";
};

struct PGNParseResult {
    std::vector<PGNGame> games;
    std::vector<std::string> errors;

    bool success() const {
        return errors.empty();
    }
};

// Parses one or more PGN games from a text buffer.
// Supports headers, comments, nested variations, NAGs,
// move numbers, and game termination markers.
PGNParseResult parsePGN(const std::string& input);

// Parses a PGN file from disk.
PGNParseResult parsePGNFile(const std::string& path);

} // namespace knightfall::tuning