
#include "core/perft.hpp"
#include "core/position.hpp"
#include "core/fen.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

using namespace knightfall;

// ============================================================
// Test 1: Starting Position Perft
// ============================================================

void testStartingPositionPerft() {

    Position position;
    position.setStartingPosition();

    assert(perft(position, 0) == 1);
    assert(perft(position, 1) == 20);
    assert(perft(position, 2) == 400);
    assert(perft(position, 3) == 8902);
    assert(perft(position, 4) == 197281);

    std::cout << "Starting Position Perft: PASSED\n";
}

// ============================================================
// Test 2: Kiwipete Perft
// ============================================================

void testKiwipetePerft() {

    Position position;

    // Canonical Kiwipete reference position.
    const std::string fen =
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

    assert(parseFEN(fen, position));

    std::cout << "\n========== KIWIPETE PERFT ==========\n";

    // Verify all three standard reference counts.
    const std::uint64_t depth1 = perft(position, 1);
    const std::uint64_t depth2 = perft(position, 2);
    const std::uint64_t depth3 = perft(position, 3);

    std::cout << "Depth 1: " << depth1 << " (Expected: 48)\n";
    std::cout << "Depth 2: " << depth2 << " (Expected: 2039)\n";
    std::cout << "Depth 3: " << depth3 << " (Expected: 97862)\n";

    assert(depth1 == 48);
    assert(depth2 == 2039);
    assert(depth3 == 97862);

    std::cout << "Kiwipete Perft: PASSED\n";
}

// ============================================================
// Main
// ============================================================

int main() {

    testStartingPositionPerft();
    testKiwipetePerft();

    std::cout << "\nAll Perft tests passed!\n";

    return 0;
}
