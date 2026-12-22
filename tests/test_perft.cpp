
#include "core/perft.hpp"
#include "core/position.hpp"
#include "core/fen.hpp"

#include <iostream>
#include <string>

using namespace knightfall;

int main() {

    Position position;
    position.setStartingPosition();

    std::cout << "\n===== STARTING POSITION: DEPTH 2 =====\n";
    perftDivide(position, 2, std::cout);

    std::cout << "\n===== STARTING POSITION: DEPTH 3 =====\n";
    perftDivide(position, 3, std::cout);

    const std::string kiwipete =
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/"
        "2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

    if (!parseFEN(kiwipete, position)) {
        std::cerr << "Kiwipete FEN parsing failed\n";
        return 1;
    }

    std::cout << "\n===== KIWIPETE: DEPTH 2 =====\n";
    perftDivide(position, 2, std::cout);

    return 0;
}

