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
// TEST 1: PUSH AND SIZE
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
// TEST 2: TWO OCCURRENCES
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
// TEST 3: THREEFOLD REPETITION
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
// TEST 4: DIFFERENT HASHES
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
// TEST 5: POP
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
// TEST 6: CLEAR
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
// TEST 7: ENDS WITH
// ============================================================

void testEndsWith() {

    RepetitionHistory history;

    CHECK(!history.endsWith(100));

    history.push(100);
    CHECK(history.endsWith(100));

    history.push(200);
    CHECK(history.endsWith(200));
    CHECK(!history.endsWith(100));

    history.pop();
    CHECK(history.endsWith(100));

    std::cout << "[PASS] Repetition history endsWith\n";
}

// ============================================================
// HELPER: MAKE MOVE AND RECORD RESULTING HASH
// ============================================================

void playMove(
    Position& position,
    RepetitionHistory& history,
    const Move& move
) {

    UndoInfo undo;

    makeMove(position, move, undo);

    // Determine whether this move is irreversible
    // for repetition purposes.
    const bool irreversible =
        typeOf(undo.movedPiece) == PieceType::PAWN ||
        isValidPiece(undo.capturedPiece) ||
        undo.previousCastlingRights != position.castlingRights;

    history.push(
        position.zobristHash,
        irreversible
    );

    CHECK(
        position.zobristHash ==
        computeZobristHash(position)
    );
}


// ============================================================
// TEST 7: REPETITION USING ACTUAL CHESS MOVES
// ============================================================

void testRealMoveRepetition() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;

    // Register the initial position.
    history.push(position.zobristHash);

    for (int cycle = 0; cycle < 2; ++cycle) {

        playMove(
            position,
            history,
            Move{
                Square::G1, Square::F3,
                PieceType::QUEEN, MoveFlag::QUIET
            }
        );

        playMove(
            position,
            history,
            Move{
                Square::G8, Square::F6,
                PieceType::QUEEN, MoveFlag::QUIET
            }
        );

        playMove(
            position,
            history,
            Move{
                Square::F3, Square::G1,
                PieceType::QUEEN, MoveFlag::QUIET
            }
        );

        playMove(
            position,
            history,
            Move{
                Square::F6, Square::G8,
                PieceType::QUEEN, MoveFlag::QUIET
            }
        );
    }

    CHECK(
        position.zobristHash ==
        computeZobristHash(position)
    );

    CHECK(history.currentPositionOccurrences() == 3);
    CHECK(history.isThreefoldRepetition());

    std::cout << "[PASS] Repetition using actual chess moves\n";
}


// ============================================================
// TEST 8: IRREVERSIBLE BOUNDARY
// ============================================================

void testIrreversibleBoundary() {

    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 2);

    // An irreversible move starts a new segment.
    history.push(300, true);

    CHECK(history.currentPositionOccurrences() == 1);

    // Previous occurrences of 100 cannot count.
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 1);
    CHECK(!history.isThreefoldRepetition());

    history.push(200);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 2);
    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Irreversible repetition boundary\n";
}


// ============================================================
// TEST 9: POP RESTORES IRREVERSIBLE BOUNDARY
// ============================================================

void testPopRestoresIrreversibleBoundary() {

    RepetitionHistory history;

    history.push(100);
    history.push(200);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 2);

    history.push(300, true);

    CHECK(history.currentPositionOccurrences() == 1);

    history.push(100);

    CHECK(history.currentPositionOccurrences() == 1);

    // Undo the reversible move.
    history.pop();

    CHECK(history.currentPositionOccurrences() == 1);

    // Undo the irreversible move.
    history.pop();

    // Previous reversible segment must be restored.
    CHECK(history.currentPositionOccurrences() == 2);
    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Pop restores irreversible boundary\n";
}


// ============================================================
// TEST 10: MULTIPLE IRREVERSIBLE BOUNDARIES
// ============================================================

void testMultipleIrreversibleBoundaries() {

    RepetitionHistory history;

    history.push(100);
    history.push(100);

    CHECK(history.currentPositionOccurrences() == 2);

    history.push(200, true);
    history.push(200);

    CHECK(history.currentPositionOccurrences() == 2);

    history.push(300, true);

    CHECK(history.currentPositionOccurrences() == 1);

    history.push(300);

    CHECK(history.currentPositionOccurrences() == 2);

    CHECK(!history.isThreefoldRepetition());

    std::cout << "[PASS] Multiple irreversible boundaries\n";
}


// ============================================================
// TEST 11: FIFTY-MOVE RULE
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
// TEST 12: SEVENTY-FIVE-MOVE RULE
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
// TEST 13: STALEMATE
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
// TEST 14: CHECKMATE IS NOT STALEMATE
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
// TEST 15: INSUFFICIENT MATERIAL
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
// TEST 16: REVERSIBLE-BOUNDARY STATE TRANSITIONS
// ============================================================

void testReversibleBoundaryState() {

    RepetitionHistory history;

    CHECK(!history.isAtReversibleBoundary());

    // Initial position starts a reversible segment.
    history.push(100);
    CHECK(history.isAtReversibleBoundary());

    // Reversible moves remain inside the segment.
    history.push(200);
    CHECK(!history.isAtReversibleBoundary());

    history.push(300);
    CHECK(!history.isAtReversibleBoundary());

    // An irreversible move starts a new segment.
    history.push(400, true);
    CHECK(history.isAtReversibleBoundary());

    // A subsequent reversible move leaves the boundary.
    history.push(500);
    CHECK(!history.isAtReversibleBoundary());

    // Undo restores the boundary state of the preceding position.
    history.pop();
    CHECK(history.isAtReversibleBoundary());

    history.pop();
    CHECK(!history.isAtReversibleBoundary());

    std::cout << "[PASS] Reversible-boundary state transitions\n";
}

// ============================================================
// MAIN
// ============================================================

int main() {

    std::cout << "\nKnightfall Draw Tests\n\n";

    testPushAndSize();
    testTwoOccurrences();
    testThreefoldRepetition();
    testDifferentHashes();
    testPop();
    testClear();
    testEndsWith();

    testRealMoveRepetition();

    testIrreversibleBoundary();
    testPopRestoresIrreversibleBoundary();
    testMultipleIrreversibleBoundaries();

    testFiftyMoveRule();
    testSeventyFiveMoveRule();

    testStalemate();
    testCheckmateIsNotStalemate();
    testInsufficientMaterial();
    testReversibleBoundaryState();

    std::cout << "\nAll draw tests passed!\n";

    return EXIT_SUCCESS;
}

