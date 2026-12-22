
#include "core/game_state.hpp"
#include "core/fen.hpp"
#include "core/movegen.hpp"
#include "core/zobrist.hpp"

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
// Test 1: Starting Position
// ============================================================

void testStartingPosition() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::ONGOING);
    CHECK(!state.isTerminal());

    std::cout << "[PASS] Starting position is ongoing\n";
}

// ============================================================
// Test 2: Check With Legal Moves
// ============================================================

void testCheckWithLegalMoves() {

    Position position;

    CHECK(parseFEN(
        "4k3/8/8/8/8/8/4r3/4K3 w - - 0 1",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::CHECK);
    CHECK(!state.isTerminal());

    std::cout << "[PASS] Check with legal moves\n";
}

// ============================================================
// Test 3: Checkmate
// ============================================================

void testCheckmate() {

    Position position;

    CHECK(parseFEN(
        "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::CHECKMATE);
    CHECK(state.isTerminal());

    std::cout << "[PASS] Checkmate detection\n";
}

// ============================================================
// Test 4: Stalemate
// ============================================================

void testStalemate() {

    Position position;

    CHECK(parseFEN(
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::STALEMATE);
    CHECK(state.isTerminal());

    std::cout << "[PASS] Stalemate detection\n";
}

// ============================================================
// Test 5: Seventy-Five-Move Rule
// ============================================================

void testSeventyFiveMoveRule() {

    Position position;

    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/K7 w - - 150 76",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::DRAW_SEVENTY_FIVE_MOVE);
    CHECK(state.isTerminal());

    std::cout << "[PASS] Seventy-five-move automatic draw\n";
}

// ============================================================
// Test 6: Insufficient Material
// ============================================================

void testInsufficientMaterial() {

    Position position;

    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/K7 w - - 0 1",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::DRAW_INSUFFICIENT_MATERIAL);
    CHECK(state.isTerminal());

    std::cout << "[PASS] Insufficient-material draw\n";
}

// ============================================================
// Test 7: Threefold Repetition Claim
// ============================================================

void testThreefoldRepetitionClaim() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;

    history.push(position.zobristHash);
    history.push(100);
    history.push(position.zobristHash);
    history.push(200);
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::ONGOING);
    CHECK(state.canClaimThreefoldRepetition);
    CHECK(!state.isTerminal());

    std::cout << "[PASS] Threefold repetition claim\n";
}

// ============================================================
// Test 8: Fifty-Move Rule Claim
// ============================================================

void testFiftyMoveRuleClaim() {

    Position position;

    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/K7 w - - 100 51",
        position
    ));

    // Use sufficient material so the position is not
    // independently an insufficient-material draw.
    CHECK(parseFEN(
        "7k/8/8/8/8/8/8/KQ6 w - - 100 51",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::ONGOING);
    CHECK(state.canClaimFiftyMoveRule);
    CHECK(!state.isTerminal());

    std::cout << "[PASS] Fifty-move rule claim\n";
}

// ============================================================
// Test 9: Checkmate Takes Precedence Over 75-Move Rule
// ============================================================

void testCheckmatePrecedence() {

    Position position;

    CHECK(parseFEN(
        "7k/6Q1/6K1/8/8/8/8/8 b - - 150 76",
        position
    ));

    RepetitionHistory history;
    history.push(position.zobristHash);

    GameState state = evaluateGameState(position, history);

    CHECK(state.status == GameStatus::CHECKMATE);
    CHECK(state.isTerminal());

    std::cout << "[PASS] Checkmate takes precedence over 75-move rule\n";
}

// ============================================================
// Main
// ============================================================

int main() {

    std::cout << "\nKnightfall Game State Tests\n\n";

    testStartingPosition();
    testCheckWithLegalMoves();
    testCheckmate();
    testStalemate();
    testSeventyFiveMoveRule();
    testInsufficientMaterial();
    testThreefoldRepetitionClaim();
    testFiftyMoveRuleClaim();
    testCheckmatePrecedence();

    std::cout << "\nAll game-state tests passed!\n";

    return EXIT_SUCCESS;
}
