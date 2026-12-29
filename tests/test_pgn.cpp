#include "tuning/pgn.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace knightfall::tuning;

// ============================================================
// Test 1: Parse a Single PGN Game
// ============================================================

void testSingleGame() {
    const std::string pgn =
        "[Event \"Test Game\"]\n"
        "[White \"Player A\"]\n"
        "[Black \"Player B\"]\n"
        "[Result \"1-0\"]\n"
        "\n"
        "1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 1-0\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.headers.at("Event") == "Test Game");
    assert(game.headers.at("White") == "Player A");
    assert(game.headers.at("Black") == "Player B");

    assert(game.moves.size() == 6);

    assert(game.moves[0] == "e4");
    assert(game.moves[1] == "e5");
    assert(game.moves[2] == "Nf3");
    assert(game.moves[3] == "Nc6");
    assert(game.moves[4] == "Bb5");
    assert(game.moves[5] == "a6");

    assert(game.result == "1-0");
}

// ============================================================
// Test 2: Parse Multiple Games
// ============================================================

void testMultipleGames() {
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

    const PGNParseResult result = parsePGN(pgn);

    // Diagnostic output
    if (!result.success()) {
        std::cerr << "\nPGN parser errors:\n";

        for (const std::string& error : result.errors) {
            std::cerr << " - " << error << '\n';
        }
    }

    std::cerr << "Parsed games: " << result.games.size() << '\n';

    for (std::size_t i = 0; i < result.games.size(); ++i) {
        const PGNGame& game = result.games[i];

        std::cerr << "\nGame " << i + 1 << ":\n";
        std::cerr << "Result: " << game.result << '\n';
        std::cerr << "Moves: ";

        for (const std::string& move : game.moves) {
            std::cerr << move << ' ';
        }

        std::cerr << '\n';
    }

    assert(result.success());
    assert(result.games.size() == 2);

    assert(result.games[0].headers.at("Event") == "Game One");
    assert(result.games[0].moves.size() == 2);
    assert(result.games[0].result == "1-0");

    assert(result.games[1].headers.at("Event") == "Game Two");
    assert(result.games[1].moves.size() == 2);
    assert(result.games[1].result == "0-1");
}
// ============================================================
// Test 3: Custom FEN Header
// ============================================================

void testCustomFENHeader() {
    const std::string pgn =
        "[Event \"Custom Position\"]\n"
        "[SetUp \"1\"]\n"
        "[FEN \"4k3/8/8/8/8/8/8/4K3 w - - 0 1\"]\n"
        "[Result \"*\"]\n"
        "\n"
        "1. Kf2 Kf7 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.headers.at("SetUp") == "1");
    assert(
        game.headers.at("FEN") ==
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1"
    );

    assert(game.moves.size() == 2);
}

// ============================================================
// Test 4: Comments
// ============================================================

void testComments() {
    const std::string pgn =
        "[Event \"Comment Test\"]\n"
        "\n"
        "1. e4 {White controls the centre} e5 "
        "; Black responds\n"
        "2. Nf3 Nc6 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.moves.size() == 4);

    assert(game.moves[0] == "e4");
    assert(game.moves[1] == "e5");
    assert(game.moves[2] == "Nf3");
    assert(game.moves[3] == "Nc6");
}

// ============================================================
// Test 5: Nested Variations
// ============================================================

void testNestedVariations() {
    const std::string pgn =
        "[Event \"Variation Test\"]\n"
        "\n"
        "1. e4 (1. d4 d5 (1... Nf6)) e5 "
        "2. Nf3 (2. Bc4) Nc6 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.moves.size() == 4);

    assert(game.moves[0] == "e4");
    assert(game.moves[1] == "e5");
    assert(game.moves[2] == "Nf3");
    assert(game.moves[3] == "Nc6");
}

// ============================================================
// Test 6: Move Numbers and NAGs
// ============================================================

void testMoveNumbersAndNAGs() {
    const std::string pgn =
        "[Event \"Move Number Test\"]\n"
        "\n"
        "1. e4 $1 e5 $2 "
        "2. Nf3 Nc6 "
        "3... Bb4 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.moves.size() == 5);

    assert(game.moves[0] == "e4");
    assert(game.moves[1] == "e5");
    assert(game.moves[2] == "Nf3");
    assert(game.moves[3] == "Nc6");
    assert(game.moves[4] == "Bb4");
}

// ============================================================
// Test 7: Game Results
// ============================================================

void testGameResults() {
    const std::string pgn =
        "[Event \"White Win\"]\n"
        "1. e4 e5 1-0\n"
        "\n"
        "[Event \"Black Win\"]\n"
        "1. d4 d5 0-1\n"
        "\n"
        "[Event \"Draw\"]\n"
        "1. Nf3 Nf6 1/2-1/2\n"
        "\n"
        "[Event \"Unfinished\"]\n"
        "1. e4 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 4);

    assert(result.games[0].result == "1-0");
    assert(result.games[1].result == "0-1");
    assert(result.games[2].result == "1/2-1/2");
    assert(result.games[3].result == "*");
}

// ============================================================
// Test 8: Annotation Glyphs
// ============================================================

// ============================================================
// Test 8: Annotation Glyphs
// ============================================================

void testAnnotationGlyphs() {
    const std::string pgn =
        "1. e4! e5? "
        "2. Nf3!! Nc6?? "
        "3. Bb5!? a6?! *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(result.success());
    assert(result.games.size() == 1);

    const PGNGame& game = result.games[0];

    assert(game.moves.size() == 6);

    assert(game.moves[0] == "e4");
    assert(game.moves[1] == "e5");
    assert(game.moves[2] == "Nf3");
    assert(game.moves[3] == "Nc6");
    assert(game.moves[4] == "Bb5");
    assert(game.moves[5] == "a6");
}

// ============================================================
// Test 9: Malformed Header
// ============================================================

void testMalformedHeader() {
    const std::string pgn =
        "[Event MissingQuotes]\n"
        "1. e4 e5 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(!result.success());
    assert(!result.errors.empty());
}

// ============================================================
// Test 10: Unexpected Closing Variation
// ============================================================

void testUnexpectedClosingVariation() {
    const std::string pgn =
        "1. e4 e5 ) 2. Nf3 *\n";

    const PGNParseResult result = parsePGN(pgn);

    assert(!result.success());
}

// ============================================================
// Test 11: Unterminated Comment
// ============================================================

void testUnterminatedComment() {
    const std::string pgn =
        "1. e4 e5 {This comment never closes";

    const PGNParseResult result = parsePGN(pgn);

    assert(!result.success());
}

// ============================================================
// Test 12: Unterminated Variation
// ============================================================

void testUnterminatedVariation() {
    const std::string pgn =
        "1. e4 (1. d4 d5 1... Nf6";

    const PGNParseResult result = parsePGN(pgn);

    assert(!result.success());
}

// ============================================================
// Test 13: File Does Not Exist
// ============================================================

void testMissingPGNFile() {
    const PGNParseResult result =
        parsePGNFile("nonexistent_test_file.pgn");

    assert(!result.success());
    assert(result.games.empty());
}

// ============================================================
// Main
// ============================================================

int main() {
    testSingleGame();
    testMultipleGames();
    testCustomFENHeader();
    testComments();
    testNestedVariations();
    testMoveNumbersAndNAGs();
    testGameResults();
    testAnnotationGlyphs();
    testMalformedHeader();
    testUnexpectedClosingVariation();
    testUnterminatedComment();
    testUnterminatedVariation();
    testMissingPGNFile();

    std::cout << "All PGN parser tests passed!\n";

    return 0;
}