
#include "core/draw.hpp"
#include "core/position.hpp"
#include "core/makemove.hpp"
#include "core/move.hpp"
#include "core/zobrist.hpp"
#include "core/fen.hpp"
#include "core/movegen.hpp"

#include <cstdlib>
#include <iostream>

using namespace knightfall;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "FAILED: " << #condition             \
                      << " at line " << __LINE__ << '\n';     \
            std::exit(EXIT_FAILURE);                          \
        }                                                     \
    } while (false)

// ============================================================
// Test 1: Push and Size
// ============================================================

void testPushAndSize() {
    RepetitionHistory history;

    CHECK(history.size() == 0);

    history.push(100);
    history.push(200);

    CHECK(history.size() == 2);

    std::cout << "[PASS] Push and size\n";
}

// ============================================================
// Test 2: Two Occurrences
// ============================================================

void testTwoOccurrences() {
    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 2);
    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Two occurrences are not threefold repetition\n";
}

// ============================================================
// Test 3: Threefold Repetition
// ============================================================

void testThreefoldRepetition() {
    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);
    history.push(300);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 3);
    CHECK(history.isThreefoldRepetition());

    std::cout << "[PASS] Threefold repetition detection\n";
}

// ============================================================
// Test 4: Different Hashes
// ============================================================

void testDifferentHashes() {
    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(300);

    CHECK(history.currentPositionOccurrences() == 1);
    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Different positions are distinguished\n";
}

// ============================================================
// Test 5: Pop
// ============================================================

void testPop() {
    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);
    history.push(300);
    history.push(100);

    CHECK(history.isThreefoldRepetition());

    history.pop();

    CHECK(history.size() == 4);
    CHECK(history.currentPositionOccurrences() == 1);
    CHECK(!history.isThreefoldRepetition());

    history.push(100);

    CHECK(history.currentPositionOccurrences() == 3);
    CHECK(history.isThreefoldRepetition());

    std::cout << "[PASS] Pop restores previous history state\n";
}

// ============================================================
// Test 6: Clear
// ============================================================

void testClear() {
    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);

    history.clear();

    CHECK(history.size() == 0);
    CHECK(history.currentPositionOccurrences() == 0);
    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Clear history\n";
}

// ============================================================
// Helper: Make a move and record resulting hash
// ============================================================

void playMove(
    Position& position,
    RepetitionHistory& history,
    const Move& move
) {
    UndoInfo undo;

    makeMove(position, move, undo);
    history.push(position.zobristHash);

    CHECK(position.zobristHash == computeZobristHash(position));
}

// ============================================================
// Test 7: Repetition Using Actual Chess Moves
// ============================================================

void testRealMoveRepetition() {
    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    for (int cycle = 0; cycle < 2; ++cycle) {

        playMove(position, history,
            Move{Square::G1, Square::F3,
                 PieceType::QUEEN, MoveFlag::QUIET});

        playMove(position, history,
            Move{Square::G8, Square::F6,
                 PieceType::QUEEN, MoveFlag::QUIET});

        playMove(position, history,
            Move{Square::F3, Square::G1,
                 PieceType::QUEEN, MoveFlag::QUIET});

        playMove(position, history,
            Move{Square::F6, Square::G8,
                 PieceType::QUEEN, MoveFlag::QUIET});
    }

    CHECK(position.zobristHash == computeZobristHash(position));
    CHECK(history.currentPositionOccurrences() == 3);
    CHECK(history.isThreefoldRepetition());

    std::cout << "[PASS] Repetition using actual chess moves\n";
}

// ============================================================
// Test 8: Fifty-Move Rule
// ============================================================

void testFiftyMoveRule() {
    Position position;
    position.setStartingPosition();

    position.halfmoveClock = 99;
    CHECK(!isFiftyMoveRuleDraw(position));

    position.halfmoveClock = 100;
    CHECK(isFiftyMoveRuleDraw(position));

    position.halfmoveClock = 120;
    CHECK(isFiftyMoveRuleDraw(position));

    std::cout << "[PASS] Fifty-move rule\n";
}

// ============================================================
// Test 9: Seventy-Five-Move Rule
// ============================================================

void testSeventyFiveMoveRule() {
    Position position;
    position.setStartingPosition();

    position.halfmoveClock = 149;
    CHECK(!isSeventyFiveMoveRuleDraw(position));

    position.halfmoveClock = 150;
    CHECK(isSeventyFiveMoveRuleDraw(position));

    position.halfmoveClock = 160;
    CHECK(isSeventyFiveMoveRuleDraw(position));

    std::cout << "[PASS] Seventy-five-move rule\n";
}

// ============================================================
// Test 10: Stalemate
// ============================================================

void testStalemate() {
    Position position;

    CHECK(parseFEN(
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
        position
    ));

    CHECK(isStalemate(position));

    std::cout << "[PASS] Stalemate detection\n";
}

// ============================================================
// Test 11: Checkmate Is Not Stalemate
// ============================================================

void testCheckmateIsNotStalemate() {
    Position position;

    CHECK(parseFEN(
        "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1",
        position
    ));

    CHECK(isKingInCheck(position, Color::BLACK));
    CHECK(!isStalemate(position));

    std::cout << "[PASS] Checkmate is not classified as stalemate\n";
}

// ============================================================
// Test 12: Insufficient Material
// ============================================================

void testInsufficientMaterial() {
    Position position;

    // King versus king.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/K7 w - - 0 1",
        position
    ));

    CHECK(isInsufficientMaterial(position));

    // King and bishop versus king.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/KB6 w - - 0 1",
        position
    ));

    CHECK(isInsufficientMaterial(position));

    // King and knight versus king.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/KN6 w - - 0 1",
        position
    ));

    CHECK(isInsufficientMaterial(position));

    // Bishop versus bishop on same-coloured squares.
    // White bishop: b1. Black bishop: e2.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/4b3/KB6 w - - 0 1",
        position
    ));

    CHECK(isInsufficientMaterial(position));

    // Bishop versus bishop on opposite-coloured squares.
    // White bishop: b1. Black bishop: f2.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/5b2/KB6 w - - 0 1",
        position
    ));

    CHECK(!isInsufficientMaterial(position));

    // Two knights versus bare king.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/KNN5 w - - 0 1",
        position
    ));

    CHECK(!isInsufficientMaterial(position));

    // Position containing a pawn.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/P7/K7 w - - 0 1",
        position
    ));

    CHECK(!isInsufficientMaterial(position));

    std::cout << "[PASS] Insufficient material detection\n";
}

// ============================================================
// Main
// ============================================================

int main() {
    std::cout << "\nKnightfall Draw Tests\n\n";

    testPushAndSize();
    testTwoOccurrences();
    testThreefoldRepetition();
    testDifferentHashes();
    testPop();
    testClear();
    testRealMoveRepetition();
    testFiftyMoveRule();
    testSeventyFiveMoveRule();
    testStalemate();
    testCheckmateIsNotStalemate();
    testInsufficientMaterial();

    std::cout << "\nAll draw tests passed!\n";

    return EXIT_SUCCESS;
}
