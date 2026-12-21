
#include "core/perft.hpp"

#include "core/movegen.hpp"
#include "core/makemove.hpp"

namespace knightfall {

std::uint64_t perft(Position& position, int depth) {

    // Base case: the current position counts as one node.
    if (depth == 0) {
        return 1;
    }

    // Generate all legal moves from the current position.
    const std::vector<Move> moves = generateLegalMoves(position);

    std::uint64_t nodes = 0;

    // Explore every legal move.
    for (const Move& move : moves) {

        UndoInfo undo;

        // Make the move.
        makeMove(position, move, undo);

        // Recursively count positions at the next depth.
        nodes += perft(position, depth - 1);

        // Restore the original position.
        unmakeMove(position, move, undo);
    }

    return nodes;
}

}
