
#include "core/perft.hpp"

#include "core/movegen.hpp"
#include "core/makemove.hpp"

#include <ostream>
#include <stdexcept>

namespace knightfall {

std::uint64_t perft(Position& position, int depth) {

    if (depth < 0) {
        throw std::invalid_argument("Perft depth cannot be negative");
    }

    if (depth == 0) {
        return 1;
    }

    const std::vector<Move> moves = generateLegalMoves(position);

    std::uint64_t nodes = 0;

    for (const Move& move : moves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        nodes += perft(position, depth - 1);

        unmakeMove(position, move, undo);
    }

    return nodes;
}

std::uint64_t perftDivide(
    Position& position,
    int depth,
    std::ostream& output
) {

    if (depth < 1) {
        throw std::invalid_argument(
            "Perft Divide requires depth >= 1"
        );
    }

    const std::vector<Move> moves = generateLegalMoves(position);

    std::uint64_t totalNodes = 0;

    for (const Move& move : moves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        const std::uint64_t nodes = perft(position, depth - 1);

        unmakeMove(position, move, undo);

        output << move.toUci() << ": " << nodes << '\n';

        totalNodes += nodes;
    }

    output << "Total nodes: " << totalNodes << '\n';

    return totalNodes;
}

}

