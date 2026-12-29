#include "tuning/san.hpp"

#include "core/fen.hpp"
#include "core/makemove.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace knightfall;
using namespace knightfall::tuning;

namespace {

Position positionFromFEN(const std::string& fen) {
    Position position;
    const bool success = parseFEN(fen, position);
    assert(success);
    return position;
}

void expectMove(
    Position& position,
    const std::string& san,
    const std::string& expectedUci
) {
    Move move{};
    std::string error;

    const bool success = resolveSAN(position, san, move, &error);

    if (!success) {
        std::cerr << "Failed to resolve " << san
                  << ": " << error << '\n';
    }

    assert(success);
    assert(move.toUci() == expectedUci);
}

} // namespace

// ============================================================
// Test 1: Ordinary Pawn and Piece Moves
// ============================================================

void testOrdinaryMoves() {
    Position position;
    position.setStartingPosition();

    expectMove(position, "e4", "e2e4");
    expectMove(position, "Nf3", "g1f3");
    expectMove(position, "d4", "d2d4");
}

// ============================================================
// Test 2: File Disambiguation
// ============================================================

void testFileDisambiguation() {
    Position position = positionFromFEN(
        "4k3/8/8/8/8/8/8/1N2KN2 w - - 0 1"
    );

    expectMove(position, "Nbd2", "b1d2");
    expectMove(position, "Nfd2", "f1d2");
}

// ============================================================
// Test 3: Ambiguous SAN
// ============================================================

void testAmbiguousSAN() {
    Position position = positionFromFEN(
        "4k3/8/8/8/8/8/8/1N2KN2 w - - 0 1"
    );

    Move move{};
    std::string error;

    assert(!resolveSAN(position, "Nd2", move, &error));
    assert(!error.empty());
}

// ============================================================
// Test 4: Pawn Capture
// ============================================================

void testPawnCapture() {
    Position position = positionFromFEN(
        "4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1"
    );

    expectMove(position, "exd5", "e4d5");
}

// ============================================================
// Test 5: En Passant
// ============================================================

void testEnPassant() {
    Position position = positionFromFEN(
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"
    );

    expectMove(position, "exd6", "e5d6");
}

// ============================================================
// Test 6: Kingside Castling
// ============================================================

void testKingSideCastling() {
    Position position = positionFromFEN(
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
    );

    expectMove(position, "O-O", "e1g1");
}

// ============================================================
// Test 7: Queenside Castling
// ============================================================

void testQueenSideCastling() {
    Position position = positionFromFEN(
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
    );

    expectMove(position, "O-O-O", "e1c1");
}

// ============================================================
// Test 8: Zero-Based Castling Notation
// ============================================================

void testZeroBasedCastling() {
    Position position = positionFromFEN(
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
    );

    expectMove(position, "0-0", "e1g1");
    expectMove(position, "0-0-0", "e1c1");
}

// ============================================================
// Test 9: Promotion
// ============================================================

void testPromotion() {
    Position position = positionFromFEN(
        "4k3/P7/8/8/8/8/8/4K3 w - - 0 1"
    );

    expectMove(position, "a8=Q", "a7a8q");
}

// ============================================================
// Test 10: Promotion Capture
// ============================================================

void testPromotionCapture() {
    Position position = positionFromFEN(
        "1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1"
    );

    expectMove(position, "axb8=Q", "a7b8q");
}

// ============================================================
// Test 11: Check and Annotation Suffixes
// ============================================================

void testSuffixNormalization() {
    Position position;
    position.setStartingPosition();

    expectMove(position, "e4!", "e2e4");
    expectMove(position, "Nf3?!", "g1f3");
}

// ============================================================
// Test 12: Invalid SAN
// ============================================================

void testInvalidSAN() {
    Position position;
    position.setStartingPosition();

    Move move{};
    std::string error;

    assert(!resolveSAN(position, "Zz4", move, &error));
    assert(!error.empty());
}

// ============================================================
// Test 13: Position Preservation
// ============================================================

void testPositionPreservation() {
    Position position;
    position.setStartingPosition();

    const std::string originalFEN = toFEN(position);
    const std::uint64_t originalHash = position.zobristHash;

    Move move{};
    std::string error;

    assert(resolveSAN(position, "e4", move, &error));

    assert(toFEN(position) == originalFEN);
    assert(position.zobristHash == originalHash);
}

// ============================================================
// Test 14: SAN Resolution Does Not Execute the Move
// ============================================================

void testResolutionDoesNotExecuteMove() {
    Position position;
    position.setStartingPosition();

    Move move{};
    assert(resolveSAN(position, "e4", move));

    UndoInfo undo{};
    makeMove(position, move, undo);

    assert(toFEN(position) ==
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"
    );

    unmakeMove(position, move, undo);

    assert(toFEN(position) ==
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
    );
}

// ============================================================
// Main
// ============================================================

int main() {
    testOrdinaryMoves();
    testFileDisambiguation();
    testAmbiguousSAN();
    testPawnCapture();
    testEnPassant();
    testKingSideCastling();
    testQueenSideCastling();
    testZeroBasedCastling();
    testPromotion();
    testPromotionCapture();
    testSuffixNormalization();
    testInvalidSAN();
    testPositionPreservation();
    testResolutionDoesNotExecuteMove();

    std::cout << "All SAN resolver tests passed!\n";

    return 0;
}