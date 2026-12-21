
#include "core/board.hpp"
#include "core/bitboard.hpp"

#include <cassert>
#include <iostream>

using namespace knightfall;

// Test 1: Empty board initialisation
void testEmptyBoard() {

    Board board;

    board.clear();

    assert(countBits(board.allOccupancy) == 0);
    assert(countBits(board.whiteOccupancy) == 0);
    assert(countBits(board.blackOccupancy) == 0);

    for (Bitboard piece : board.pieces) {
        assert(piece == EMPTY_BB);
    }

    std::cout << "[PASS] Empty board initialisation\n";
}

// Test 2: Starting position
void testStartingPosition() {

    Board board;

    board.setStartingPosition();

    // Verify total piece counts
    assert(countBits(board.allOccupancy) == 32);
    assert(countBits(board.whiteOccupancy) == 16);
    assert(countBits(board.blackOccupancy) == 16);

    // Verify white pieces
    assert(board.pieces[0] == rankMask(1));

    assert(board.pieces[1] ==
        (squareBB(1) | squareBB(6)));

    assert(board.pieces[2] ==
        (squareBB(2) | squareBB(5)));

    assert(board.pieces[3] ==
        (squareBB(0) | squareBB(7)));

    assert(board.pieces[4] == squareBB(3));
    assert(board.pieces[5] == squareBB(4));

    // Verify black pieces
    assert(board.pieces[6] == rankMask(6));

    assert(board.pieces[7] ==
        (squareBB(57) | squareBB(62)));

    assert(board.pieces[8] ==
        (squareBB(58) | squareBB(61)));

    assert(board.pieces[9] ==
        (squareBB(56) | squareBB(63)));

    assert(board.pieces[10] == squareBB(59));
    assert(board.pieces[11] == squareBB(60));

    std::cout << "[PASS] Starting position\n";
}

// Test 3: Occupancy consistency
void testOccupancyConsistency() {

    Board board;

    board.setStartingPosition();

    Bitboard white = EMPTY_BB;
    Bitboard black = EMPTY_BB;

    for (int i = 0; i < 6; ++i) {

        white |= board.pieces[i];
        black |= board.pieces[i + 6];
    }

    assert(white == board.whiteOccupancy);
    assert(black == board.blackOccupancy);

    assert((white | black) == board.allOccupancy);

    std::cout << "[PASS] Occupancy consistency\n";
}

// Test 4: No overlapping pieces
void testNoOverlappingPieces() {

    Board board;

    board.setStartingPosition();

    Bitboard occupied = EMPTY_BB;

    for (Bitboard piece : board.pieces) {

        assert((occupied & piece) == EMPTY_BB);

        occupied |= piece;
    }

    std::cout << "[PASS] No overlapping pieces\n";
}

// Test 5: Rank and file masks
void testRankAndFileMasks() {

    for (int i = 0; i < 8; ++i) {

        assert(countBits(rankMask(i)) == 8);
        assert(countBits(fileMask(i)) == 8);
    }

    std::cout << "[PASS] Rank and file masks\n";
}

// Main test runner
int main() {

    std::cout << "\nKnightfall Board Tests\n\n";

    testEmptyBoard();
    testStartingPosition();
    testOccupancyConsistency();
    testNoOverlappingPieces();
    testRankAndFileMasks();

    std::cout << "\nAll board tests passed!\n";

    return 0;
}

