#include "core/draw.hpp"
#include "core/fen.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"
#include "core/search.hpp"
#include "core/transposition_table.hpp"

#include <algorithm>
#include <atomic>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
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
            // UCI requires this response even while a search is running.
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

            int depth = 8;
            std::string option;
            while (input >> option) {
                if (option == "depth") {
                    if (!(input >> depth) || depth < 1) {
                        depth = 8;
                    }
                    break;
                }
            }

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
                 depth,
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
                        &stopFlag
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
