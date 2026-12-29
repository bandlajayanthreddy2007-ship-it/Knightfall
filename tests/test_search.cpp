#include "core/search.hpp"

#include "core/fen.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"
#include "core/zobrist.hpp"
#include "core/tt_reuse.hpp"
#include "core/tt_bounds.hpp"

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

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


bool loadPosition(Position& position, const std::string& fen) {

    const bool parsed = parseFEN(fen, position);

    check(parsed, "FEN parses");

    return parsed;
}


// ============================================================
// Existing Search Tests
// ============================================================

void testStartingPositionSearch() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Starting-position history is accepted");

    check(result.bestMove.has_value(),
          "Search returns a move");

    check(result.nodesSearched > 0,
          "Search visits nodes");

    check(position.zobristHash == originalPosition.zobristHash,
          "Search restores the root position hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Search restores the root board");

    check(position.sideToMove == originalPosition.sideToMove,
          "Search restores side to move");

    check(history.size() == originalHistorySize,
          "Search restores repetition-history size");

    check(history.endsWith(position.zobristHash),
          "Search leaves the root hash at the end of history");

    if (result.bestMove.has_value()) {

        std::vector<Move> legalMoves =
            generateLegalMoves(position);

        bool found = false;

        for (const Move& move : legalMoves) {

            if (move.from == result.bestMove->from &&
                move.to == result.bestMove->to &&
                move.promotion == result.bestMove->promotion &&
                move.flag == result.bestMove->flag) {

                found = true;
                break;
            }
        }

        check(found, "Returned best move is legal");
    }
}


void testRejectsMismatchedHistory() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash + 1U);

    const SearchResult result =
        searchBestMove(position, history, 1);

    check(!result.validHistory,
          "Mismatched root history is rejected");

    check(!result.bestMove.has_value(),
          "Rejected search has no best move");
}


void testRejectsInvalidDepth() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 0);

    check(!result.validHistory,
          "Depth zero is rejected by public search API");
}


void testCheckmate() {

    Position position;

    if (!loadPosition(
            position,
            "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Checkmate position history is accepted");

    check(!result.bestMove.has_value(),
          "Checkmate has no legal best move");

    check(result.score == -SEARCH_MATE_SCORE,
          "Checkmate receives a losing mate score");
}


void testStalemate() {

    Position position;

    if (!loadPosition(
            position,
            "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Stalemate position history is accepted");

    check(!result.bestMove.has_value(),
          "Stalemate has no legal best move");

    check(result.score == 0,
          "Stalemate is scored as zero");
}


void testInsufficientMaterial() {

    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/8/K7 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Insufficient-material history is accepted");

    check(!result.bestMove.has_value(),
          "Automatic draw returns no best move");

    check(result.score == 0,
          "Insufficient material is scored as zero");
}


void testSeventyFiveMoveDraw() {

    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/8/KR6 w - - 150 76")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 1);

    check(result.validHistory,
          "75-move position history is accepted");

    check(result.score == 0,
          "75-move automatic draw is scored as zero");
}


void testBlackPerspectiveEvaluation() {

    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/4P3/K7 b - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 1);

    check(result.validHistory,
          "Black-to-move position history is accepted");

    check(result.bestMove.has_value(),
          "Black receives a legal move");

    check(result.score < 0,
          "Evaluation is from the side-to-move perspective");
}


// ============================================================
// Quiescence Search Tests
// ============================================================

void testQuiescenceFindsMateAtHorizon() {

    Position position;

    // White can deliver Qg7#.
    // At depth 1, the resulting checkmate is encountered
    // immediately beyond the normal search horizon.
    if (!loadPosition(
            position,
            "7k/5Q2/6K1/8/8/8/8/8 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult result =
        searchBestMove(position, history, 1);

    check(result.validHistory,
          "Horizon-mate position history is accepted");

    check(result.bestMove.has_value(),
          "Search finds a mating move at the horizon");

    check(result.score >= SEARCH_MATE_SCORE - 1,
          "Quiescence recognises mate beyond normal depth");

    check(position.zobristHash == originalPosition.zobristHash,
          "Quiescence search restores the root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Quiescence search restores the root board");

    check(history.size() == originalHistorySize,
          "Quiescence search restores repetition history");

    if (result.bestMove.has_value()) {

        UndoInfo undo;

        makeMove(position, *result.bestMove, undo);

        const std::vector<Move> opponentMoves =
            generateLegalMoves(position);

        const bool opponentInCheck =
            isKingInCheck(position, position.sideToMove);

        check(
            opponentMoves.empty() && opponentInCheck,
            "Returned horizon move actually delivers checkmate"
        );

        unmakeMove(position, *result.bestMove, undo);
    }
}


void testQuiescencePreservesPositionAfterSearch() {

    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/4p3/KR6 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Tactical position history is accepted");

    check(result.nodesSearched > 0,
          "Tactical search visits nodes");

    check(position.zobristHash == originalPosition.zobristHash,
          "Tactical search restores position hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Tactical search restores board");

    check(position.sideToMove == originalPosition.sideToMove,
          "Tactical search restores side to move");

    check(history.size() == originalHistorySize,
          "Tactical search restores history size");

    check(history.endsWith(position.zobristHash),
          "Tactical search preserves final history hash");
}


// ============================================================
// Late Move Reduction (LMR) Regression Tests
// ============================================================

// This is a black-box tactical regression test. It does not inspect
// the private reduction counter; it verifies that enabling LMR does
// not lose a straightforward mate-in-one in a deeper search.
void testLMRPreservesMateInOne() {

    Position position;

    if (!loadPosition(
            position,
            "7k/5Q2/6K1/8/8/8/8/8 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult result =
        searchBestMove(position, history, 4);

    check(result.validHistory,
          "LMR mate regression accepts valid history");

    check(result.bestMove.has_value(),
          "LMR mate regression returns a mating move");

    check(result.score >= SEARCH_MATE_SCORE - 1,
          "LMR search preserves mate-in-one score");

    if (result.bestMove.has_value()) {
        UndoInfo undo;
        makeMove(position, *result.bestMove, undo);

        const std::vector<Move> opponentMoves =
            generateLegalMoves(position);

        const bool opponentInCheck =
            isKingInCheck(position, position.sideToMove);

        check(
            opponentMoves.empty() && opponentInCheck,
            "LMR search's returned move is checkmate"
        );

        unmakeMove(position, *result.bestMove, undo);
    }

    check(position.zobristHash == originalPosition.zobristHash,
          "LMR mate search restores root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "LMR mate search restores root board");

    check(history.size() == originalHistorySize,
          "LMR mate search restores repetition history");
}


// Exercise a deeper search where LMR can become eligible for later
// quiet moves. Verify deterministic output and complete state
// restoration. This checks externally observable behaviour, not the
// exact number of reductions performed internally.
void testLMRDeepSearchIsStableAndRestoresState() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult first =
        searchBestMove(position, history, 5);

    check(first.validHistory,
          "LMR deep search accepts valid history");

    check(first.bestMove.has_value(),
          "LMR deep search returns a move");

    check(first.nodesSearched > 0,
          "LMR deep search visits nodes");

    check(position.zobristHash == originalPosition.zobristHash,
          "LMR deep search restores root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "LMR deep search restores root board");

    check(position.sideToMove == originalPosition.sideToMove,
          "LMR deep search restores side to move");

    check(history.size() == originalHistorySize,
          "LMR deep search restores history size");

    check(history.endsWith(position.zobristHash),
          "LMR deep search preserves root history hash");

    const SearchResult second =
        searchBestMove(position, history, 5);

    check(second.validHistory,
          "Repeated LMR deep search accepts valid history");

    check(first.bestMove.has_value() == second.bestMove.has_value(),
          "Repeated LMR searches agree on best-move availability");

    if (first.bestMove.has_value() && second.bestMove.has_value()) {
        check(*first.bestMove == *second.bestMove,
              "Repeated LMR searches return the same best move");
    }

    check(first.score == second.score,
          "Repeated LMR searches return the same score");

    check(first.nodesSearched == second.nodesSearched,
          "Repeated LMR searches visit the same number of nodes");

    check(position.zobristHash == originalPosition.zobristHash,
          "Repeated LMR search restores root hash");

    check(history.size() == originalHistorySize,
          "Repeated LMR search restores history size");
}


// ============================================================
// Move Ordering Regression Tests
// ============================================================

void testSearchFindsHighValueCapture() {

    Position position;

    // White's rook can capture Black's queen on a8.
    if (!loadPosition(
            position,
            "q6k/8/8/8/8/8/8/R5K1 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Capture-ordering test accepts valid history");

    check(result.bestMove.has_value(),
          "Capture-ordering test returns a move");

    if (result.bestMove.has_value()) {
        check(result.bestMove->isCapture(),
              "Search selects a capture in the queen-winning position");
    }

    check(position.zobristHash == originalPosition.zobristHash,
          "Capture search restores the root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Capture search restores the root board");

    check(history.size() == 1 &&
          history.endsWith(position.zobristHash),
          "Capture search restores repetition history");
}


void testSearchPromotesPawn() {

    Position position;

    // White's pawn on a7 can promote to deliver checkmate.
    // The white king on g6 protects the promotion square.
    if (!loadPosition(
            position,
            "7k/P7/6K1/8/8/8/8/8 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const SearchResult result =
        searchBestMove(position, history, 2);

    check(result.validHistory,
          "Promotion-ordering test accepts valid history");

    check(result.bestMove.has_value(),
          "Promotion-ordering test returns a move");

    if (result.bestMove.has_value()) {

        check(result.bestMove->isPromotion(),
              "Search selects a promotion that delivers mate");

        check(result.bestMove->promotion == PieceType::QUEEN,
              "Search prefers queen promotion");

        UndoInfo undo;
        makeMove(position, *result.bestMove, undo);

        const std::vector<Move> opponentMoves =
            generateLegalMoves(position);

        const bool opponentInCheck =
            isKingInCheck(position, position.sideToMove);

        check(
            opponentMoves.empty() && opponentInCheck,
            "Promotion delivers checkmate"
        );

        unmakeMove(position, *result.bestMove, undo);
    }

    check(position.zobristHash == originalPosition.zobristHash,
          "Promotion search restores the root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Promotion search restores the root board");

    check(history.size() == 1 &&
          history.endsWith(position.zobristHash),
          "Promotion search restores repetition history");
}


void testMoveOrderingSearchIsDeterministic() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult first =
        searchBestMove(position, history, 4);

    const SearchResult second =
        searchBestMove(position, history, 4);

    check(first.validHistory && second.validHistory,
          "Repeated ordering searches accept valid history");

    check(first.bestMove.has_value() && second.bestMove.has_value(),
          "Repeated ordering searches both return a move");

    if (first.bestMove.has_value() && second.bestMove.has_value()) {
        check(*first.bestMove == *second.bestMove,
              "Repeated searches return the same best move");
    }

    check(first.score == second.score,
          "Repeated searches return the same score");

    check(first.nodesSearched == second.nodesSearched,
          "Repeated searches visit the same number of nodes");

    check(history.size() == 1 &&
          history.endsWith(position.zobristHash),
          "Repeated searches leave the root position and history unchanged");
}


// ============================================================
// Consolidated Tactical Search Regression Tests
// ============================================================

void testTacticalPosition(
    const std::string& name,
    const std::string& fen,
    const std::string& expectedMove,
    int expectedFromDepth,
    bool rejectExpectedMove = false
) {
    Position position;

    if (!loadPosition(position, fen)) {
        return;
    }

    const Position originalPosition = position;
    const std::uint64_t originalHash = position.zobristHash;

    bool casePassed = true;

    for (int depth = 2; depth <= 6; ++depth) {
        RepetitionHistory history;
        history.push(position.zobristHash);
        const std::size_t originalHistorySize = history.size();

        const SearchResult result =
            searchBestMove(position, history, depth);

        const std::string actualMove = result.bestMove.has_value()
            ? result.bestMove->toUci()
            : "None";

        const std::string depthLabel =
            name + " at depth " + std::to_string(depth);

        check(result.validHistory,
              depthLabel + ": search accepts valid history");

        check(result.bestMove.has_value(),
              depthLabel + ": search returns a legal move");

        check(result.nodesSearched > 0,
              depthLabel + ": search visits nodes");

        if (!expectedMove.empty() && depth >= expectedFromDepth) {
            const bool moveMatches = actualMove == expectedMove;
            check(
                rejectExpectedMove ? !moveMatches : moveMatches,
                depthLabel + (rejectExpectedMove
                    ? ": avoids poisoned capture " + expectedMove
                    : ": selects expected move " + expectedMove)
            );
        }

        check(position.zobristHash == originalHash,
              depthLabel + ": restores root Zobrist hash");

        check(position.board.pieces == originalPosition.board.pieces,
              depthLabel + ": restores root piece bitboards");

        check(position.sideToMove == originalPosition.sideToMove,
              depthLabel + ": restores side to move");

        check(position.castlingRights == originalPosition.castlingRights,
              depthLabel + ": restores castling rights");

        check(position.enPassantSquare == originalPosition.enPassantSquare,
              depthLabel + ": restores en-passant square");

        check(position.halfmoveClock == originalPosition.halfmoveClock,
              depthLabel + ": restores halfmove clock");

        check(history.size() == originalHistorySize,
              depthLabel + ": restores repetition-history size");

        check(history.endsWith(originalHash),
              depthLabel + ": preserves root hash in repetition history");

        if (!result.validHistory || !result.bestMove.has_value() ||
            position.zobristHash != originalHash ||
            position.board.pieces != originalPosition.board.pieces ||
            position.sideToMove != originalPosition.sideToMove ||
            position.castlingRights != originalPosition.castlingRights ||
            position.enPassantSquare != originalPosition.enPassantSquare ||
            position.halfmoveClock != originalPosition.halfmoveClock ||
            history.size() != originalHistorySize ||
            !history.endsWith(originalHash)) {
            casePassed = false;
        }

        if (!expectedMove.empty() && depth >= expectedFromDepth) {
            const bool moveMatches = actualMove == expectedMove;
            if (rejectExpectedMove ? moveMatches : !moveMatches) {
                casePassed = false;
            }
        }
    }

    check(casePassed, name + ": consolidated tactical regression case passes");
}

void testConsolidatedTacticalSearchCases() {
    std::cout << "\nConsolidated Tactical Search Tests\n";

    testTacticalPosition(
        "Starting position",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "",
        2
    );

    testTacticalPosition(
        "High-value capture",
        "4k3/8/8/3q4/4P3/8/8/4K2R w - - 0 1",
        "e4d5",
        3
    );

    testTacticalPosition(
        "Promotion",
        "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
        "a7a8q",
        2
    );

    testTacticalPosition(
        "Poisoned capture",
        "3rk3/8/8/3p4/8/8/8/3QK3 w - - 0 1",
        "d1d5",
        3,
        true
    );

    testTacticalPosition(
        "X-ray exchange",
        "3rk3/8/8/R2b4/8/8/8/3QK3 w - - 0 1",
        "a5d5",
        2
    );

    testTacticalPosition(
        "Quiet checkmate",
        "7k/8/5KQ1/8/8/8/8/8 w - - 0 1",
        "g6g7",
        2
    );
}


// ============================================================
// Draw-Claim Regression Tests
// ============================================================

void testSearchPreservesThreefoldDrawClaim() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;

    // Three occurrences of the current root position.
    history.push(position.zobristHash);
    history.push(position.zobristHash);
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const SearchResult result =
        searchBestMove(position, history, 3);

    check(result.validHistory,
          "Threefold-claim search accepts valid history");

    check(result.drawClaimAvailable,
          "Search recognises available threefold claim");

    check(result.score >= 0,
          "Search does not choose a result worse than claiming a draw");

    check(position.zobristHash == originalPosition.zobristHash,
          "Threefold-claim search restores root position");

    check(history.size() == 3,
          "Threefold-claim search restores history size");

    check(history.endsWith(position.zobristHash),
          "Threefold-claim search preserves root history hash");
}


void testSearchPreservesFiftyMoveDrawClaim() {

    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/8/KR6 w - - 100 76")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const SearchResult result =
        searchBestMove(position, history, 3);

    check(result.validHistory,
          "Fifty-move-claim search accepts valid history");

    check(result.drawClaimAvailable,
          "Search recognises available fifty-move claim");

    check(result.score >= 0,
          "Search preserves the option to claim a draw");

    check(position.zobristHash == originalPosition.zobristHash,
          "Fifty-move-claim search restores root position");

    check(history.size() == 1,
          "Fifty-move-claim search restores history size");

    check(history.endsWith(position.zobristHash),
          "Fifty-move-claim search preserves root history hash");
}


void testTTScoreReuseEligibility() {

    using knightfall::detail::canReuseTTScore;

    check(
        canReuseTTScore(true, false, 20, 20, 8, 6),
        "TT score reuse allowed when all conditions are satisfied"
    );

    check(
        !canReuseTTScore(true, false, 20, 21, 8, 6),
        "TT score reuse rejected for halfmove-clock mismatch"
    );

    check(
        !canReuseTTScore(false, false, 20, 20, 8, 6),
        "TT score reuse rejected outside reversible boundary"
    );

    check(
        !canReuseTTScore(true, true, 20, 20, 8, 6),
        "TT score reuse rejected when draw claim is available"
    );

    check(
        !canReuseTTScore(true, false, 20, 20, 5, 6),
        "TT score reuse rejected when stored depth is insufficient"
    );

    check(
        canReuseTTScore(true, false, 20, 20, 6, 6),
        "TT score reuse allowed at equal search depth"
    );
}


void testTTBoundCutoffRules() {

    using knightfall::detail::canCutoffWithTTBound;

    constexpr int alpha = 40;
    constexpr int beta = 60;

    check(
        canCutoffWithTTBound(BoundType::EXACT, 10, alpha, beta),
        "EXACT TT bound always permits score reuse"
    );

    check(
        canCutoffWithTTBound(BoundType::LOWERBOUND, beta, alpha, beta),
        "LOWERBOUND cuts off when TT score equals beta"
    );

    check(
        canCutoffWithTTBound(BoundType::LOWERBOUND, 75, alpha, beta),
        "LOWERBOUND cuts off when TT score exceeds beta"
    );

    check(
        !canCutoffWithTTBound(BoundType::LOWERBOUND, beta - 1, alpha, beta),
        "LOWERBOUND does not cut off below beta"
    );

    check(
        canCutoffWithTTBound(BoundType::UPPERBOUND, alpha, alpha, beta),
        "UPPERBOUND cuts off when TT score equals alpha"
    );

    check(
        canCutoffWithTTBound(BoundType::UPPERBOUND, 25, alpha, beta),
        "UPPERBOUND cuts off when TT score is below alpha"
    );

    check(
        !canCutoffWithTTBound(BoundType::UPPERBOUND, alpha + 1, alpha, beta),
        "UPPERBOUND does not cut off above alpha"
    );
}


void testSearchReportsRealTTActivity() {

    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const SearchResult result =
        searchBestMove(position, history, 5);

    check(result.validHistory,
          "TT instrumentation search accepts valid history");

    check(result.ttProbes > 0,
          "Search performs real transposition-table probes");

    check(result.ttHits > 0,
          "Search records at least one real transposition-table hit");

    check(result.ttScoreCutoffs > 0,
          "Search reuses a stored TT score to cut off a search");

    check(result.ttScoreCutoffs <= result.ttHits,
          "TT score cutoffs never exceed TT hits");

    check(history.endsWith(position.zobristHash),
          "TT instrumentation search restores root position/history");
}


// ============================================================
// Evaluation-parameter search integration tests
// ============================================================

void testSearchDefaultEvaluationParametersAreEquivalent() {
    Position position;
    position.setStartingPosition();

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult implicitDefaults =
        searchBestMove(position, history, 3);

    const EvalParams defaultParams{};
    const SearchResult explicitDefaults =
        searchBestMove(
            position, history, 3,
            true, true, true, true,
            LMRPolicy::CURRENT, defaultParams);

    check(implicitDefaults.validHistory && explicitDefaults.validHistory,
          "Default-parameter searches accept valid history");

    check(implicitDefaults.bestMove == explicitDefaults.bestMove,
          "Explicit default parameters preserve the best move");

    check(implicitDefaults.score == explicitDefaults.score,
          "Explicit default parameters preserve the search score");

    check(implicitDefaults.nodesSearched == explicitDefaults.nodesSearched,
          "Explicit default parameters preserve node count");

    check(position.zobristHash == originalPosition.zobristHash,
          "Default-parameter searches restore root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Default-parameter searches restore root board");

    check(history.size() == originalHistorySize &&
          history.endsWith(position.zobristHash),
          "Default-parameter searches restore repetition history");
}

void testCustomEvaluationParametersReachSearch() {
    Position position;

    if (!loadPosition(
            position,
            "7k/8/8/8/8/8/4P3/K7 w - - 0 1")) {
        return;
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const Position originalPosition = position;
    const std::size_t originalHistorySize = history.size();

    const SearchResult defaultResult =
        searchBestMove(position, history, 2);

    EvalParams customParams{};
    customParams.pawnValue = 200;

    const SearchResult customResult =
        searchBestMove(
            position, history, 2,
            true, true, true, true,
            LMRPolicy::CURRENT, customParams);

    check(defaultResult.validHistory && customResult.validHistory,
          "Custom-parameter searches accept valid history");

    check(defaultResult.bestMove.has_value() && customResult.bestMove.has_value(),
          "Custom-parameter searches return legal moves");

    check(customResult.score > defaultResult.score,
          "Custom pawn value influences the search evaluation");

    check(position.zobristHash == originalPosition.zobristHash,
          "Custom-parameter search restores root hash");

    check(position.board.pieces == originalPosition.board.pieces,
          "Custom-parameter search restores root board");

    check(position.sideToMove == originalPosition.sideToMove,
          "Custom-parameter search restores side to move");

    check(history.size() == originalHistorySize &&
          history.endsWith(position.zobristHash),
          "Custom-parameter search restores repetition history");
}

} // namespace


int main() {

    std::cout << "\nKnightfall Search Tests\n\n";

    testStartingPositionSearch();
    testRejectsMismatchedHistory();
    testRejectsInvalidDepth();
    testCheckmate();
    testStalemate();
    testInsufficientMaterial();
    testSeventyFiveMoveDraw();
    testBlackPerspectiveEvaluation();

    testQuiescenceFindsMateAtHorizon();
    testQuiescencePreservesPositionAfterSearch();

    testLMRPreservesMateInOne();
    testLMRDeepSearchIsStableAndRestoresState();

    testSearchFindsHighValueCapture();
    testSearchPromotesPawn();
    testMoveOrderingSearchIsDeterministic();

    testConsolidatedTacticalSearchCases();

    testSearchPreservesThreefoldDrawClaim();
    testSearchPreservesFiftyMoveDrawClaim();
    testTTScoreReuseEligibility();
    testTTBoundCutoffRules();
    testSearchReportsRealTTActivity();

    testSearchDefaultEvaluationParametersAreEquivalent();
    testCustomEvaluationParametersReachSearch();

    if (failures != 0) {

        std::cerr
            << "\n"
            << failures
            << " search test(s) failed.\n";

        return EXIT_FAILURE;
    }

    std::cout << "\nAll search tests passed!\n";

    return EXIT_SUCCESS;
}
