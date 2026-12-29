#pragma once

#include "tuning/pgn.hpp"

#include <string>
#include <vector>

namespace knightfall::tuning {

struct ReplayedGame {
    std::map<std::string, std::string> headers;

    std::string result = "*";

    // Position before the first move.
    std::string initialFEN;

    // Position after each successfully replayed ply.
    // Index 0 is the position after the first move.
    std::vector<std::string> positions;
};

struct ReplayResult {
    std::vector<ReplayedGame> games;
    std::vector<std::string> errors;

    bool success() const {
        return errors.empty();
    }
};

// Replays one parsed PGN game.
// Returns false if the starting position or any SAN move is invalid.
bool replayPGNGame(
    const PGNGame& game,
    ReplayedGame& replayed,
    std::string* error = nullptr
);

// Replays every game in a parsed PGN collection.
ReplayResult replayPGNGames(const PGNParseResult& parsed);

} // namespace knightfall::tuning