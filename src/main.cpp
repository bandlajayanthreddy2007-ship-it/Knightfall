
#include "core/board.hpp"
#include "core/bitboard.hpp"

#include <iostream>

int main() {

    knightfall::Board board;

    board.setStartingPosition();

    std::cout << "Knightfall Chess Engine\n\n";

    std::cout << board.toString();

    std::cout << "\nTotal pieces: "
              << knightfall::countBits(board.allOccupancy)
              << '\n';

    std::cout << "White pieces: "
              << knightfall::countBits(board.whiteOccupancy)
              << '\n';

    std::cout << "Black pieces: "
              << knightfall::countBits(board.blackOccupancy)
              << '\n';

    return 0;
}
