#include "tuning/pgn.hpp"
#include "tuning/replay.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace knightfall::tuning;

// ============================================================
// Test 1: Replay a Complete Starting-Position Game
// ============================================================

void testStartingPositionReplay() {
    const std::string pgn =
        "[Event \"Replay Test\"]\n"
        "[Result \"1-0\"]\n"
        "\n"
        "1. e4 e5 2. Nf3 Nc6 1-0\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());
    assert(parsed.games.size() == 1);

    ReplayedGame replayed;
    std::string error;

    assert(replayPGNGame(parsed.games[0], replayed, &error));

    assert(replayed.positions.size() == 4);
    assert(replayed.result == "1-0");

    assert(
        replayed.positions[0] ==
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"
    );

    assert(
        replayed.positions[1] ==
        "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2"
    );
}

// ============================================================
// Test 2: Custom FEN Replay
// ============================================================

void testCustomFENReplay() {
    const std::string pgn =
        "[Event \"Custom FEN\"]\n"
        "[SetUp \"1\"]\n"
        "[FEN \"4k3/8/8/8/8/8/8/4K3 w - - 0 1\"]\n"
        "[Result \"*\"]\n"
        "\n"
        "1. Kf2 Kf7 *\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    ReplayedGame replayed;
    std::string error;

    assert(replayPGNGame(parsed.games[0], replayed, &error));

    assert(
        replayed.initialFEN ==
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1"
    );

    assert(replayed.positions.size() == 2);
}

// ============================================================
// Test 3: Capture Replay
// ============================================================

void testCaptureReplay() {
    const std::string pgn =
        "[Result \"*\"]\n"
        "\n"
        "1. e4 d5 2. exd5 *\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    ReplayedGame replayed;
    assert(replayPGNGame(parsed.games[0], replayed));

    assert(replayed.positions.size() == 3);

    assert(
        replayed.positions[2] ==
        "rnbqkbnr/ppp1pppp/8/3P4/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 2"
    );
}

// ============================================================
// Test 4: Castling Replay
// ============================================================

void testCastlingReplay() {
    const std::string pgn =
        "[FEN \"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1\"]\n"
        "[Result \"*\"]\n"
        "\n"
        "1. O-O *\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    ReplayedGame replayed;
    assert(replayPGNGame(parsed.games[0], replayed));

    assert(
        replayed.positions[0] ==
        "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1"
    );
}

// ============================================================
// Test 5: Promotion Replay
// ============================================================

void testPromotionReplay() {
    const std::string pgn =
        "[FEN \"4k3/P7/8/8/8/8/8/4K3 w - - 0 1\"]\n"
        "[Result \"*\"]\n"
        "\n"
        "1. a8=Q *\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    ReplayedGame replayed;
    assert(replayPGNGame(parsed.games[0], replayed));

    assert(
        replayed.positions[0] ==
        "Q3k3/8/8/8/8/8/8/4K3 b - - 0 1"
    );
}

// ============================================================
// Test 6: Invalid SAN
// ============================================================

void testInvalidSAN() {
    const std::string pgn =
        "1. e4 Zz4 *\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    ReplayedGame replayed;
    std::string error;

    assert(!replayPGNGame(parsed.games[0], replayed, &error));
    assert(!error.empty());
}

// ============================================================
// Test 7: Multiple Game Replay
// ============================================================

void testMultipleGameReplay() {
    const std::string pgn =
        "[Event \"Game One\"]\n"
        "[Result \"1-0\"]\n"
        "\n"
        "1. e4 e5 1-0\n"
        "\n"
        "[Event \"Game Two\"]\n"
        "[Result \"0-1\"]\n"
        "\n"
        "1. d4 d5 0-1\n";

    const PGNParseResult parsed = parsePGN(pgn);

    assert(parsed.success());

    const ReplayResult replayed = replayPGNGames(parsed);

    assert(replayed.success());
    assert(replayed.games.size() == 2);

    assert(replayed.games[0].positions.size() == 2);
    assert(replayed.games[1].positions.size() == 2);
}

// ============================================================
// Test 8: Failed Replay Does Not Modify Output
// ============================================================

void testFailedReplayPreservesOutput() {
    ReplayedGame replayed;
    replayed.result = "1-0";
    replayed.initialFEN = "preserved";

    PGNGame game;
    game.moves = {"Zz4"};

    assert(!replayPGNGame(game, replayed));

    assert(replayed.result == "1-0");
    assert(replayed.initialFEN == "preserved");
}

// ============================================================
// Main
// ============================================================

int main() {
    testStartingPositionReplay();
    testCustomFENReplay();
    testCaptureReplay();
    testCastlingReplay();
    testPromotionReplay();
    testInvalidSAN();
    testMultipleGameReplay();
    testFailedReplayPreservesOutput();

    std::cout << "All PGN replay tests passed!\n";

    return 0;
}