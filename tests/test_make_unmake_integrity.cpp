
#include "core/position.hpp"
#include "core/movegen.hpp"
#include "core/makemove.hpp"
#include "core/fen.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

using namespace knightfall;

// ------------------------------------------------------------
// Position Equality
// ------------------------------------------------------------

bool samePosition(const Position& a, const Position& b) {

    return a.board.pieces == b.board.pieces &&
           a.board.whiteOccupancy == b.board.whiteOccupancy &&
           a.board.blackOccupancy == b.board.blackOccupancy &&
           a.board.allOccupancy == b.board.allOccupancy &&
           a.sideToMove == b.sideToMove &&
           a.castlingRights == b.castlingRights &&
           a.enPassantSquare == b.enPassantSquare &&
           a.halfmoveClock == b.halfmoveClock &&
           a.fullmoveNumber == b.fullmoveNumber &&
           a.zobristHash == b.zobristHash;
}

// ------------------------------------------------------------
// Recursive Make/Unmake Integrity Test
// ------------------------------------------------------------

std::uint64_t testRecursiveIntegrity(
    Position& position,
    int depth
) {

    if (depth == 0) {
        return 1;
    }

    const Position original = position;

    const std::vector<Move> moves = generateLegalMoves(position);

    std::uint64_t nodes = 0;

    for (const Move& move : moves) {

        UndoInfo undo;

        makeMove(position, move, undo);

        nodes += testRecursiveIntegrity(position, depth - 1);

        unmakeMove(position, move, undo);

        // Every branch must restore the exact parent position.
        assert(samePosition(position, original));
    }

    return nodes;
}

// ------------------------------------------------------------
// Test 1: Starting Position
// ------------------------------------------------------------

void testStartingPositionIntegrity() {

    Position position;
    position.setStartingPosition();

    const Position original = position;

    const std::uint64_t nodes =
        testRecursiveIntegrity(position, 3);

    assert(samePosition(position, original));
    assert(nodes == 8902);

    std::cout << "Starting Position: PASSED\n";
    std::cout << "Depth 3 nodes: " << nodes << '\n';
}

// ------------------------------------------------------------
// Test 2: Kiwipete
// ------------------------------------------------------------

void testKiwipeteIntegrity() {

    Position position;

    const std::string fen =
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/"
        "2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

    assert(parseFEN(fen, position));

    const Position original = position;

    const std::uint64_t nodes =
        testRecursiveIntegrity(position, 2);

    assert(samePosition(position, original));
    assert(nodes == 2039);

    std::cout << "Kiwipete: PASSED\n";
    std::cout << "Depth 2 nodes: " << nodes << '\n';
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int main() {

    testStartingPositionIntegrity();
    testKiwipeteIntegrity();

    std::cout << "\nAll recursive make/unmake integrity tests passed!\n";

    return 0;
}
