#include "core/draw.hpp"
#include "core/fen.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"
#include "core/search.hpp"
#include "core/transposition_table.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using namespace knightfall;

std::mutex outputMutex;

void printLine(const std::string& line) {
    std::lock_guard<std::mutex> lock(outputMutex);
    std::cout << line << std::endl;
}

bool isIrreversibleMove(const UndoInfo& undo, const Position& position) {
    return typeOf(undo.movedPiece) == PieceType::PAWN ||
           undo.capturedPiece != Piece::NONE ||
           undo.previousCastlingRights != position.castlingRights;
}

void resetHistory(const Position& position, RepetitionHistory& history) {
    history.clear();
    history.push(position.zobristHash, false);
}

bool applyUciMove(
    Position& position,
    RepetitionHistory& history,
    const std::string& uciMove
) {
    std::vector<Move> legalMoves = generateLegalMoves(position);
    const auto found = std::find_if(
        legalMoves.begin(),
        legalMoves.end(),
        [&uciMove](const Move& move) {
            return move.toUci() == uciMove;
        }
    );

    if (found == legalMoves.end()) {
        return false;
    }

    UndoInfo undo;
    makeMove(position, *found, undo);
    history.push(
        position.zobristHash,
        isIrreversibleMove(undo, position)
    );
    return true;
}

bool parsePositionCommand(
    std::istringstream& input,
    Position& position,
    RepetitionHistory& history,
    std::string& error
) {
    std::string token;
    if (!(input >> token)) {
        error = "position command missing position type";
        return false;
    }

    Position candidate;
    if (token == "startpos") {
        candidate.setStartingPosition();
    } else if (token == "fen") {
        std::string fen;
        for (int field = 0; field < 6; ++field) {
            std::string part;
            if (!(input >> part)) {
                error = "incomplete FEN in position command";
                return false;
            }
            if (!fen.empty()) {
                fen += ' ';
            }
            fen += part;
        }
        if (!parseFEN(fen, candidate)) {
            error = "invalid FEN";
            return false;
        }
    } else {
        error = "expected startpos or fen after position";
        return false;
    }

    RepetitionHistory candidateHistory;
    resetHistory(candidate, candidateHistory);

    while (input >> token) {
        if (token == "moves") {
            continue;
        }
        if (!applyUciMove(candidate, candidateHistory, token)) {
            error = "illegal or malformed move: " + token;
            return false;
        }
    }

    position = candidate;
    history = std::move(candidateHistory);
    return true;
}

void stopAndJoin(std::thread& worker, std::atomic_bool& stopFlag) {
    if (worker.joinable()) {
        stopFlag.store(true, std::memory_order_relaxed);
        worker.join();
    }
    stopFlag.store(false, std::memory_order_relaxed);
}

struct GoOptions {
    int depth = 128;
    bool infinite = false;
    std::int64_t moveTimeMs = -1;
    std::int64_t whiteTimeMs = -1;
    std::int64_t blackTimeMs = -1;
    std::int64_t whiteIncrementMs = 0;
    std::int64_t blackIncrementMs = 0;
    int movesToGo = 30;
};

// Keep UCI-provided durations within a practical range. This also makes all
// subsequent millisecond arithmetic and steady_clock deadline additions safe.
constexpr std::int64_t MAX_UCI_TIME_MS = 24LL * 60 * 60 * 1000;

bool readNonNegative(std::istringstream& input, std::int64_t& value) {
    std::int64_t parsed = 0;
    if (!(input >> parsed) || parsed < 0) {
        return false;
    }
    value = std::min(parsed, MAX_UCI_TIME_MS);
    return true;
}

GoOptions parseGoOptions(std::istringstream& input) {
    GoOptions options;
    std::string token;

    while (input >> token) {
        if (token == "depth") {
            int value = 0;
            if (input >> value && value > 0) {
                options.depth = std::min(value, 128);
            }
        } else if (token == "movetime") {
            readNonNegative(input, options.moveTimeMs);
        } else if (token == "wtime") {
            readNonNegative(input, options.whiteTimeMs);
        } else if (token == "btime") {
            readNonNegative(input, options.blackTimeMs);
        } else if (token == "winc") {
            readNonNegative(input, options.whiteIncrementMs);
        } else if (token == "binc") {
            readNonNegative(input, options.blackIncrementMs);
        } else if (token == "movestogo") {
            std::int64_t value = 0;
            if (readNonNegative(input, value) && value > 0) {
                options.movesToGo = static_cast<int>(
                    std::min<std::int64_t>(value, 1000)
                );
            }
        } else if (token == "infinite") {
            options.infinite = true;
        } else if (token == "ponder") {
            // Pondering is not implemented; continue parsing other limits.
        } else {
            // Unsupported UCI go tokens are ignored. Their following values
            // are also read as tokens and ignored unless they are recognised
            // option names.
        }
    }

    return options;
}

SearchLimits makeSearchLimits(const GoOptions& options, Color sideToMove) {
    SearchLimits limits;
    if (options.infinite) {
        return limits;
    }

    using Clock = std::chrono::steady_clock;
    std::int64_t budgetMs = -1;

    if (options.moveTimeMs >= 0) {
        const std::int64_t reserve = std::min<std::int64_t>(
            50,
            std::max<std::int64_t>(5, options.moveTimeMs / 10)
        );
        budgetMs = std::max<std::int64_t>(1, options.moveTimeMs - reserve);
    } else {
        const std::int64_t remaining = sideToMove == Color::WHITE
            ? options.whiteTimeMs
            : options.blackTimeMs;
        const std::int64_t increment = sideToMove == Color::WHITE
            ? options.whiteIncrementMs
            : options.blackIncrementMs;

        if (remaining >= 0) {
            const std::int64_t reserve = std::min<std::int64_t>(
                500,
                std::max<std::int64_t>(20, remaining / 20)
            );
            const std::int64_t usable = std::max<std::int64_t>(1, remaining - reserve);
            const std::int64_t base = usable / options.movesToGo;
            const std::int64_t incrementPart = increment * 4 / 5;
            const std::int64_t softMs = std::clamp<std::int64_t>(
                base + incrementPart,
                1,
                std::max<std::int64_t>(1, usable / 2)
            );
            budgetMs = std::min(
                usable,
                std::max(softMs + 50, softMs * 3 / 2)
            );
            limits.softDeadline = Clock::now() +
                std::chrono::milliseconds(softMs);
        }
    }

    if (budgetMs >= 0) {
        const auto now = Clock::now();
        if (!limits.softDeadline.has_value()) {
            limits.softDeadline = now +
                std::chrono::milliseconds(std::max<std::int64_t>(1, budgetMs * 3 / 4));
        }
        limits.hardDeadline = now + std::chrono::milliseconds(budgetMs);
    }

    return limits;
}

} // namespace

int main() {
    using namespace knightfall;

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    resetHistory(position, history);

    // The table is owned by the UCI session and survives individual searches.
    TranspositionTable transpositionTable(16);

    std::thread searchWorker;
    std::atomic_bool stopFlag{false};

    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::string command;
        input >> command;

        if (command.empty()) {
            continue;
        }

        if (command == "uci") {
            printLine("id name Knightfall");
            printLine("id author Knightfall");
            printLine("uciok");
        } else if (command == "isready") {
            printLine("readyok");
        } else if (command == "stop") {
            stopAndJoin(searchWorker, stopFlag);
        } else if (command == "quit") {
            stopAndJoin(searchWorker, stopFlag);
            break;
        } else if (command == "ucinewgame") {
            stopAndJoin(searchWorker, stopFlag);
            transpositionTable.clear();
            position.setStartingPosition();
            resetHistory(position, history);
        } else if (command == "position") {
            stopAndJoin(searchWorker, stopFlag);
            std::string error;
            if (!parsePositionCommand(input, position, history, error)) {
                printLine("info string position rejected: " + error);
            }
        } else if (command == "go") {
            stopAndJoin(searchWorker, stopFlag);

            const GoOptions options = parseGoOptions(input);
            const SearchLimits limits = makeSearchLimits(options, position.sideToMove);

            Position searchPosition = position;
            RepetitionHistory searchHistory = history;
            std::vector<Move> legalMoves = generateLegalMoves(searchPosition);
            if (legalMoves.empty()) {
                printLine("bestmove 0000");
                continue;
            }

            const Move fallbackMove = legalMoves.front();
            stopFlag.store(false, std::memory_order_relaxed);

            searchWorker = std::thread(
                [searchPosition = std::move(searchPosition),
                 searchHistory = std::move(searchHistory),
                 fallbackMove,
                 depth = options.depth,
                 limits,
                 &transpositionTable,
                 &stopFlag]() mutable {
                    SearchResult result = searchBestMove(
                        searchPosition,
                        searchHistory,
                        depth,
                        true,
                        true,
                        true,
                        true,
                        LMRPolicy::CURRENT,
                        EvalParams{},
                        true,
                        true,
                        true,
                        false,
                        -1,
                        -1,
                        -1,
                        &transpositionTable,
                        &stopFlag,
                        limits
                    );

                    if (result.completedDepth > 0) {
                        std::ostringstream info;
                        info << "info depth " << result.completedDepth
                             << " score cp " << result.score
                             << " nodes " << result.nodesSearched;
                        printLine(info.str());
                    }

                    const Move bestMove = result.bestMove.value_or(fallbackMove);
                    printLine("bestmove " + bestMove.toUci());
                }
            );
        } else {
            printLine("info string unknown command: " + command);
        }
    }

    stopAndJoin(searchWorker, stopFlag);
    return 0;
}
