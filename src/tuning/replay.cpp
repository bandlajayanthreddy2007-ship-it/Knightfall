#include "tuning/replay.hpp"

#include "tuning/san.hpp"

#include "core/fen.hpp"
#include "core/makemove.hpp"
#include "core/position.hpp"

#include <sstream>
#include <string>
#include <utility>

namespace knightfall::tuning {

namespace {

constexpr const char* STARTING_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

std::string getStartingFEN(const PGNGame& game) {
    const auto fen = game.headers.find("FEN");

    if (fen != game.headers.end()) {
        return fen->second;
    }

    return STARTING_FEN;
}

std::string moveError(
    const Position& position,
    std::size_t ply,
    const std::string& san,
    const std::string& reason
) {
    std::ostringstream message;

    message << "PGN replay failed at ply " << (ply + 1)
            << ", fullmove " << position.fullmoveNumber
            << ", side "
            << (position.sideToMove == Color::WHITE ? "White" : "Black")
            << ", SAN '" << san << "': "
            << reason;

    return message.str();
}

} // namespace

bool replayPGNGame(
    const PGNGame& game,
    ReplayedGame& replayed,
    std::string* error
) {
    if (error != nullptr) {
        error->clear();
    }

    Position position;

    const std::string startingFEN = getStartingFEN(game);

    if (!parseFEN(startingFEN, position)) {
        if (error != nullptr) {
            *error = "Invalid starting FEN: " + startingFEN;
        }

        return false;
    }

    ReplayedGame candidate;

    candidate.headers = game.headers;
    candidate.result = game.result;
    candidate.initialFEN = toFEN(position);

    candidate.positions.reserve(game.moves.size());

    for (std::size_t ply = 0; ply < game.moves.size(); ++ply) {
        const std::string& san = game.moves[ply];

        Move move{};
        std::string sanError;

        if (!resolveSAN(position, san, move, &sanError)) {
            if (error != nullptr) {
                *error = moveError(position, ply, san, sanError);
            }

            return false;
        }

        UndoInfo undo{};
        makeMove(position, move, undo);

        candidate.positions.push_back(toFEN(position));
    }

    replayed = std::move(candidate);
    return true;
}

ReplayResult replayPGNGames(const PGNParseResult& parsed) {
    ReplayResult result;

    if (!parsed.success()) {
        result.errors = parsed.errors;
        return result;
    }

    result.games.reserve(parsed.games.size());

    for (std::size_t index = 0; index < parsed.games.size(); ++index) {
        ReplayedGame replayed;
        std::string error;

        if (!replayPGNGame(parsed.games[index], replayed, &error)) {
            std::ostringstream message;

            message << "Game " << (index + 1) << ": " << error;

            result.errors.push_back(message.str());
            continue;
        }

        result.games.push_back(std::move(replayed));
    }

    return result;
}

} // namespace knightfall::tuning