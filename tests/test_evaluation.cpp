
#include "core/evaluation.hpp"
#include "core/fen.hpp"

#include <iostream>
#include <string>

using namespace knightfall;

namespace {

int failures = 0;

void check(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "[PASS] " << message << '\n';
    } else {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
}

bool load(Position& position, const std::string& fen,
          const std::string& description) {
    const bool parsed = parseFEN(fen, position);
    check(parsed, description);
    return parsed;
}

void testStartingPosition() {
    Position position;

    if (!load(position,
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "Starting position FEN parses")) {
        return;
    }

    check(evaluateMaterial(position) == 0,
          "Starting position has equal material");

    check(evaluatePosition(position) == 0,
          "Starting position evaluation is symmetric");
}

void testMaterialEvaluation() {
    Position position;

    if (!load(position, "7k/8/8/8/8/8/4P3/K7 w - - 0 1",
              "White extra pawn FEN parses")) return;

    check(evaluateMaterial(position) == 100,
          "White extra pawn is worth 100 centipawns");

    if (!load(position, "7k/8/8/8/8/8/8/K3p3 b - - 0 1",
              "Black extra pawn FEN parses")) return;

    check(evaluateMaterial(position) == -100,
          "Black extra pawn is worth -100 centipawns");
}

void testPawnStructure() {
    Position position;

    if (!load(position, "7k/8/8/8/8/3P4/3P4/7K w - - 0 1",
              "Doubled pawn FEN parses")) return;

    const int doubledScore = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/8/4P3/3P4/7K w - - 0 1",
              "Non-doubled pawn FEN parses")) return;

    check(evaluatePosition(position) > doubledScore,
          "Doubled pawns are penalised");

    if (!load(position, "7k/8/8/8/3P3P/8/8/K7 w - - 0 1",
              "Isolated pawns FEN parses")) return;

    const int isolatedScore = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/3PP3/8/8/K7 w - - 0 1",
              "Connected pawns FEN parses")) return;

    check(evaluatePosition(position) > isolatedScore,
          "Isolated pawns are penalised relative to connected pawns");

    // White passed pawn on e6.
    if (!load(position, "7k/8/4P3/8/8/8/8/K7 w - - 0 1",
              "Advanced passed pawn FEN parses")) return;

    const int advancedScore = evaluatePosition(position);

    // White passed pawn on e4.
    if (!load(position, "7k/8/8/8/4P3/8/8/K7 w - - 0 1",
              "Less advanced passed pawn FEN parses")) return;

    const int lessAdvancedScore = evaluatePosition(position);

    check(advancedScore > lessAdvancedScore,
          "More advanced passed pawn receives a larger bonus");

    // Vertical mirror with colours exchanged:
    // White pawn e6 -> Black pawn e3.
    // White king a1 -> Black king a8.
    // Black king h8 -> White king h1.
    if (!load(position, "k7/8/8/8/8/4p3/8/7K b - - 0 1",
              "Mirrored black passed pawn FEN parses")) return;

    const int blackPassedScore = evaluatePosition(position);

    std::cout << "\nPassed-pawn symmetry diagnostics:\n";
    std::cout << "White advanced pawn score: " << advancedScore << '\n';
    std::cout << "Black mirrored pawn score: " << blackPassedScore << '\n';
    std::cout << "Expected black score: " << -advancedScore << '\n';

    check(advancedScore == -blackPassedScore,
          "Passed pawn evaluation is colour-symmetric");
}

void testPiecePlacement() {
    Position position;

    if (!load(position, "7k/8/8/8/3N4/8/8/K7 w - - 0 1",
              "Central knight FEN parses")) return;

    const int centralScore = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/7N/8/8/K7 w - - 0 1",
              "Edge knight FEN parses")) return;

    check(centralScore > evaluatePosition(position),
          "Centralised knight scores higher than edge knight");
}

void testBishopPair() {
    Position position;

    if (!load(position, "7k/8/8/8/8/8/8/KB1B4 w - - 0 1",
              "White bishop pair FEN parses")) return;

    const int whiteScore = evaluatePosition(position);

    // White bishops b1 and d1 -> Black bishops b8 and d8.
    // White king a1 -> Black king a8.
    // Black king h8 -> White king h1.
    if (!load(position, "kb1b4/8/8/8/8/8/8/7K b - - 0 1",
              "Mirrored black bishop pair FEN parses")) return;

    check(whiteScore == -evaluatePosition(position),
          "Mirrored bishop pairs have opposite evaluations");
}

void testRookFiles() {
    Position position;

    if (!load(position, "7k/8/8/8/R7/8/8/K7 w - - 0 1",
              "White rook open-file FEN parses")) return;

    const int openScore = evaluatePosition(position);

    if (!load(position, "7k/8/p7/8/R7/8/8/K7 w - - 0 1",
              "White rook semi-open-file FEN parses")) return;

    check(openScore > evaluatePosition(position),
          "Rook on open file scores higher than on semi-open file");

    if (!load(position, "k7/8/8/r7/8/8/8/7K b - - 0 1",
              "Mirrored black rook FEN parses")) return;

    check(openScore == -evaluatePosition(position),
          "Mirrored rook positions have opposite evaluations");
}

void testMobility() {
    Position position;

    if (!load(position, "7k/8/8/8/3N4/2P5/PP6/K7 w - - 0 1",
              "Open central knight FEN parses")) return;

    const int openScore = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/3N4/1P6/2P1P3/K7 w - - 0 1",
              "Restricted knight FEN parses")) return;

    check(openScore > evaluatePosition(position),
          "Knight with more available destination squares scores higher");
}

void testKnightOutpost() {
    Position position;

    if (!load(position, "7k/8/8/8/3N4/2P5/8/K7 w - - 0 1",
              "Protected knight outpost FEN parses")) return;

    const int whiteScore = evaluatePosition(position);

    // White knight d4 -> Black knight d5.
    // White pawn c3 -> Black pawn c6.
    // White king a1 -> Black king a8.
    // Black king h8 -> White king h1.
    if (!load(position, "k7/8/2p5/3n4/8/8/8/7K b - - 0 1",
              "Mirrored black knight outpost FEN parses")) return;

    check(whiteScore == -evaluatePosition(position),
          "Mirrored knight outposts have opposite evaluations");
}

void testKingSafety() {
    Position position;

    if (!load(position, "7k/8/8/8/8/8/5PPP/6K1 w - - 0 1",
              "White king with pawn shield FEN parses")) return;

    const int shieldedScore = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/8/8/PPP5/6K1 w - - 0 1",
              "White king without immediate pawn shield FEN parses")) return;

    check(shieldedScore > evaluatePosition(position),
          "Pawn shield improves king safety evaluation");

    if (!load(position, "7k/8/8/8/8/8/8/6K1 w - - 0 1",
              "King on g1 FEN parses")) return;

    const int g1Score = evaluatePosition(position);

    if (!load(position, "7k/8/8/8/8/8/8/4K3 w - - 0 1",
              "King on e1 FEN parses")) return;

    check(g1Score > evaluatePosition(position),
          "King on castled-side square receives placement bonus");

    if (!load(position, "7k/8/8/8/8/2n5/8/4K3 w - - 0 1",
              "Enemy knight near king FEN parses")) return;

    const int pressuredScore = evaluatePosition(position);

    if (!load(position, "n6k/8/8/8/8/8/8/4K3 w - - 0 1",
              "Enemy knight away from king FEN parses")) return;

    check(pressuredScore < evaluatePosition(position),
          "Enemy knight pressure reduces king safety evaluation");

    // Vertical mirror:
    // White king g1 -> Black king g8.
    // White pawns f2, g2, h2 -> Black pawns f7, g7, h7.
    // Black king h8 -> White king h1.
    if (!load(position, "6k1/5ppp/8/8/8/8/8/7K b - - 0 1",
              "Mirrored black pawn shield FEN parses")) return;

    check(shieldedScore == -evaluatePosition(position),
          "King safety evaluation is colour-symmetric");
}

} // namespace

int main() {
    testStartingPosition();
    testMaterialEvaluation();
    testPawnStructure();
    testPiecePlacement();
    testBishopPair();
    testRookFiles();
    testMobility();
    testKnightOutpost();
    testKingSafety();

    if (failures == 0) {
        std::cout << "\nAll evaluation tests passed!\n";
        return 0;
    }

    std::cerr << "\n" << failures << " evaluation test(s) failed.\n";
    return 1;
}



   