#include "core/search.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"
#include "core/makemove.hpp"
#include "core/movegen.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace knightfall;

struct BenchmarkPosition {
    std::string name;
    std::string fen;
    std::string expectedBestMove = "";
    int expectedFromDepth = 2;
};

struct BenchmarkRun {
    int score = 0;
    std::string bestMove = "None";

    std::uint64_t nodes = 0;
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;
    std::uint64_t lmrAttempts = 0;
    std::uint64_t lmrOnePlyReductions = 0;
    std::uint64_t lmrTwoPlyReductions = 0;
    std::uint64_t lmrFailLows = 0;
    std::uint64_t lmrReductions = 0;
    std::uint64_t lmrResearches = 0;
    std::uint64_t lmrVerificationScoreChanges = 0;
    std::uint64_t lmrPvsResearches = 0;
    std::uint64_t lmrPvsScoreChanges = 0;
    std::uint64_t lmrFailLowVerifications = 0;
    std::uint64_t lmrFalseFailLows = 0;
    std::uint64_t lmrFailLowVerificationNodes = 0;
    std::vector<LMRFailLowTrace> lmrFalseFailLowTraces;

    double elapsedMs = 0.0;
};

struct BenchmarkSummary {
    BenchmarkRun reference;
    double medianMs = 0.0;
    double nps = 0.0;
    bool consistent = true;
};

constexpr int MIN_DEPTH = 2;
constexpr int MAX_DEPTH = 7;
constexpr int WARMUP_RUNS = 1;
constexpr int MEASURED_RUNS = 5;

BenchmarkRun executeSearch(
    const BenchmarkPosition& test,
    int depth,
    bool useTranspositionTable
) {
    Position position;

    if (!parseFEN(test.fen, position)) {
        throw std::runtime_error(
            "Failed to parse FEN: " + test.name
        );
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const auto start = std::chrono::steady_clock::now();

    const SearchResult result =
        searchBestMove(
            position,
            history,
            depth,
            useTranspositionTable
        );

    const auto end = std::chrono::steady_clock::now();

    BenchmarkRun run;

    run.score = result.score;
    run.nodes = result.nodesSearched;

    run.ttProbes = result.ttProbes;
    run.ttHits = result.ttHits;
    run.ttScoreCutoffs = result.ttScoreCutoffs;
    run.lmrAttempts = result.lmrAttempts;
    run.lmrOnePlyReductions = result.lmrOnePlyReductions;
    run.lmrTwoPlyReductions = result.lmrTwoPlyReductions;
    run.lmrFailLows = result.lmrFailLows;
    run.lmrReductions = result.lmrReductions;
    run.lmrResearches = result.lmrResearches;
    run.lmrVerificationScoreChanges = result.lmrVerificationScoreChanges;
    run.lmrPvsResearches = result.lmrPvsResearches;
    run.lmrPvsScoreChanges = result.lmrPvsScoreChanges;
    run.lmrFailLowVerifications = result.lmrFailLowVerifications;
    run.lmrFalseFailLows = result.lmrFalseFailLows;
    run.lmrFailLowVerificationNodes =
        result.lmrFailLowVerificationNodes;
    run.lmrFalseFailLowTraces = result.lmrFalseFailLowTraces;

    if (result.bestMove.has_value()) {
        run.bestMove = result.bestMove->toUci();
    }

    run.elapsedMs =
        std::chrono::duration<double, std::milli>(
            end - start
        ).count();

    if (!result.validHistory) {
        throw std::runtime_error(
            "Search rejected valid benchmark history: " +
            test.name
        );
    }

    if (!useTranspositionTable &&
        (run.ttProbes != 0 ||
         run.ttHits != 0 ||
         run.ttScoreCutoffs != 0)) {
        throw std::runtime_error(
            "TT statistics were non-zero with TT disabled: " +
            test.name
        );
    }

    return run;
}


BenchmarkRun executeSearchWithOptions(
    const BenchmarkPosition& test,
    int depth,
    bool useTranspositionTable,
    bool useTTScoreCutoffs,
    bool useTTMoveOrdering,
    bool useLMR = true,
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT,
    bool useHistoryHeuristic = true,
    bool useHistoryMoveOrdering = true,
    bool useHistoryUpdates = true,
    bool verifyLMRFailLows = false,
    int lmrDisabledPly = -1,
    int lmrPly1MinMoveIndex = -1,
    int lmrEnabledOnlyPly = -1
) {
    Position position;

    if (!parseFEN(test.fen, position)) {
        throw std::runtime_error(
            "Failed to parse FEN: " + test.name
        );
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const auto start = std::chrono::steady_clock::now();

    const SearchResult result = searchBestMove(
        position,
        history,
        depth,
        useTranspositionTable,
        useTTScoreCutoffs,
        useTTMoveOrdering,
        useLMR,
        lmrPolicy,
        EvalParams{},
        useHistoryHeuristic,
        useHistoryMoveOrdering,
        useHistoryUpdates,
        verifyLMRFailLows,
        lmrDisabledPly,
        lmrPly1MinMoveIndex,
        lmrEnabledOnlyPly
    );

    const auto end = std::chrono::steady_clock::now();

    BenchmarkRun run;
    run.score = result.score;
    run.nodes = result.nodesSearched;
    run.ttProbes = result.ttProbes;
    run.ttHits = result.ttHits;
    run.ttScoreCutoffs = result.ttScoreCutoffs;
    run.lmrAttempts = result.lmrAttempts;
    run.lmrOnePlyReductions = result.lmrOnePlyReductions;
    run.lmrTwoPlyReductions = result.lmrTwoPlyReductions;
    run.lmrFailLows = result.lmrFailLows;
    run.lmrReductions = result.lmrReductions;
    run.lmrResearches = result.lmrResearches;
    run.lmrVerificationScoreChanges = result.lmrVerificationScoreChanges;
    run.lmrPvsResearches = result.lmrPvsResearches;
    run.lmrPvsScoreChanges = result.lmrPvsScoreChanges;
    run.lmrFailLowVerifications = result.lmrFailLowVerifications;
    run.lmrFalseFailLows = result.lmrFalseFailLows;
    run.lmrFailLowVerificationNodes =
        result.lmrFailLowVerificationNodes;
    run.lmrFalseFailLowTraces = result.lmrFalseFailLowTraces;

    if (result.bestMove.has_value()) {
        run.bestMove = result.bestMove->toUci();
    }

    run.elapsedMs =
        std::chrono::duration<double, std::milli>(
            end - start
        ).count();

    if (!result.validHistory) {
        throw std::runtime_error(
            "Search rejected valid benchmark history: " + test.name
        );
    }

    return run;
}


void runRootMoveScoreIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int ROOT_DEPTH = 6;

    Position root;
    if (!parseFEN(test.fen, root)) {
        throw std::runtime_error("Failed to parse FEN: " + test.name);
    }

    const std::vector<Move> legalMoves = generateLegalMoves(root);

    std::cout << "\n========================================\n"
              << "ROOT-MOVE SCORE ISOLATION (TT/HISTORY OFF)\n"
              << "Position: " << test.name << "\n"
              << "Root depth: " << ROOT_DEPTH << "\n"
              << "Each root move is searched independently with a full window.\n"
              << "LMR OFF is the reference; LMR ON uses the current policy.\n"
              << "========================================\n";

    struct RootMoveResult {
        std::string move;
        int referenceScore = 0;
        int lmrScore = 0;
        std::uint64_t referenceNodes = 0;
        std::uint64_t lmrNodes = 0;
        std::uint64_t lmrReductions = 0;
    };

    std::vector<RootMoveResult> results;
    results.reserve(legalMoves.size());

    for (const Move& move : legalMoves) {
        auto searchMove = [&](bool useLMR) {
            Position child = root;
            RepetitionHistory history;
            history.push(child.zobristHash);

            UndoInfo undo;
            makeMove(child, move, undo);
            const bool irreversible =
                typeOf(undo.movedPiece) == PieceType::PAWN ||
                isValidPiece(undo.capturedPiece) ||
                undo.previousCastlingRights != child.castlingRights;
            history.push(child.zobristHash, irreversible);

            return searchFixedRootMove(
                child,
                history,
                ROOT_DEPTH,
                useLMR,
                LMRPolicy::CURRENT,
                false,
                false,
                false
            );
        };

        const SearchResult reference = searchMove(false);
        const SearchResult lmr = searchMove(true);
        if (!reference.validHistory || !lmr.validHistory) {
            throw std::runtime_error("Fixed-root-move search rejected history");
        }

        RootMoveResult row;
        row.move = move.toUci();
        row.referenceScore = -reference.score;
        row.lmrScore = -lmr.score;
        row.referenceNodes = reference.nodesSearched;
        row.lmrNodes = lmr.nodesSearched;
        row.lmrReductions = lmr.lmrReductions;
        results.push_back(row);
    }

    std::cout << std::left
              << std::setw(9) << "Move"
              << std::setw(13) << "No-LMR score"
              << std::setw(11) << "LMR score"
              << std::setw(9) << "Delta"
              << std::setw(14) << "No-LMR nodes"
              << std::setw(13) << "LMR nodes"
              << "Reductions\n";

    for (const RootMoveResult& row : results) {
        const int delta = row.lmrScore - row.referenceScore;
        std::cout << std::left
                  << std::setw(9) << row.move
                  << std::setw(13) << row.referenceScore
                  << std::setw(11) << row.lmrScore
                  << std::setw(9) << delta
                  << std::setw(14) << row.referenceNodes
                  << std::setw(13) << row.lmrNodes
                  << row.lmrReductions << '\n';
    }

    const auto changed = std::count_if(
        results.begin(), results.end(),
        [](const RootMoveResult& row) {
            return row.referenceScore != row.lmrScore;
        }
    );
    std::cout << "Root moves with changed scores: " << changed
              << " / " << results.size() << '\n';
    std::cout << "========================================\n";
}

void runLMRPolicyDiagnostic(
    const std::vector<BenchmarkPosition>& positions
) {
    struct PolicyConfiguration {
        const char* name;
        LMRPolicy policy;
    };

    // The reference comes first so the others can be compared with it.
    const PolicyConfiguration policies[] = {
        {"disabled", LMRPolicy::DISABLED},
        {"adaptive", LMRPolicy::CURRENT},
        {"one-ply", LMRPolicy::ONE_PLY},
        {"later", LMRPolicy::LATER_MOVES_ONLY}
    };

    std::cout << "\nLMR POLICY DIAGNOSTIC (non-gating)\n"
              << "Depth is the root depth. Two-ply reductions need a node "
                 "depth >= 6, so root depth >= 7.\n"
              << "Each TT setting is compared with LMR disabled under "
                 "the same setting. Times are single runs.\n";

    for (const auto& test : positions) {
        std::cout << "\n" << test.name << '\n'
                  << "d TT  policy    score best   nodes      attempts "
                     "1-ply    2-ply    research faillow  ms       vs-ref\n";

        for (int depth : {5, 6, 7}) {
            for (bool tt : {false, true}) {
                BenchmarkRun reference;

                for (const auto& policy : policies) {
                    const BenchmarkRun run = executeSearchWithOptions(
                        test, depth, tt, tt, tt, true, policy.policy
                    );

                    if (policy.policy == LMRPolicy::DISABLED) {
                        reference = run;
                    }

                    std::cout << std::left
                        << std::setw(2) << depth
                        << std::setw(4) << (tt ? "on" : "off")
                        << std::setw(10) << policy.name
                        << std::setw(6) << run.score
                        << std::setw(7) << run.bestMove
                        << std::setw(11) << run.nodes
                        << std::setw(9) << run.lmrAttempts
                        << std::setw(9) << run.lmrOnePlyReductions
                        << std::setw(9) << run.lmrTwoPlyReductions
                        << std::setw(9) << run.lmrResearches
                        << std::setw(9) << run.lmrFailLows
                        << std::setw(9) << std::fixed
                        << std::setprecision(1) << run.elapsedMs
                        << (run.score != reference.score ? "SCORE"
                            : run.bestMove != reference.bestMove ? "MOVE"
                            : "same")
                        << '\n';
                }
            }
        }
    }
}

bool resultsAreConsistent(
    const BenchmarkRun& reference,
    const BenchmarkRun& current
) {
    return
        reference.score == current.score &&
        reference.bestMove == current.bestMove &&
        reference.nodes == current.nodes &&
        reference.ttProbes == current.ttProbes &&
        reference.ttHits == current.ttHits &&
        reference.ttScoreCutoffs == current.ttScoreCutoffs &&
        reference.lmrAttempts == current.lmrAttempts &&
        reference.lmrOnePlyReductions == current.lmrOnePlyReductions &&
        reference.lmrTwoPlyReductions == current.lmrTwoPlyReductions &&
        reference.lmrFailLows == current.lmrFailLows &&
        reference.lmrReductions == current.lmrReductions &&
        reference.lmrResearches == current.lmrResearches;
}

BenchmarkSummary summarizeRuns(
    const std::vector<BenchmarkRun>& runs
) {
    if (runs.empty()) {
        throw std::runtime_error("Cannot summarize an empty benchmark");
    }

    BenchmarkSummary summary;
    summary.reference = runs.front();

    for (const auto& run : runs) {
        if (!resultsAreConsistent(summary.reference, run)) {
            summary.consistent = false;
            break;
        }
    }

    std::vector<double> times;
    times.reserve(runs.size());

    for (const auto& run : runs) {
        times.push_back(run.elapsedMs);
    }

    std::sort(times.begin(), times.end());
    summary.medianMs = times[times.size() / 2];

    summary.nps =
        summary.medianMs > 0.0
            ? static_cast<double>(summary.reference.nodes) /
                  (summary.medianMs / 1000.0)
            : 0.0;

    return summary;
}

bool runBenchmark(const BenchmarkPosition& test) {
    bool benchmarkPassed = true;

    std::cout << "\n========================================\n";
    std::cout << "Position: " << test.name << '\n';
    std::cout << "========================================\n";

    std::cout
        << std::left
        << std::setw(7)  << "Depth"
        << std::setw(11) << "TT ON N"
        << std::setw(11) << "TT OFF N"
        << std::setw(11) << "Node Red%"
        << std::setw(11) << "ON ms"
        << std::setw(11) << "OFF ms"
        << std::setw(10) << "Speedup"
        << std::setw(11) << "ON NPS"
        << std::setw(11) << "OFF NPS"
        << std::setw(11) << "ON Hits"
        << std::setw(11) << "ON Cut"
        << std::setw(12) << "Score"
        << std::setw(12) << "Best Move"
        << std::setw(12) << "Consistency"
        << "Expected\n";

    for (int depth = MIN_DEPTH; depth <= MAX_DEPTH; ++depth) {
        // Warm up both configurations before collecting measurements.
        for (int i = 0; i < WARMUP_RUNS; ++i) {
            executeSearch(test, depth, true);
            executeSearch(test, depth, false);
        }

        std::vector<BenchmarkRun> ttOnRuns;
        std::vector<BenchmarkRun> ttOffRuns;

        ttOnRuns.reserve(MEASURED_RUNS);
        ttOffRuns.reserve(MEASURED_RUNS);

        // Alternate execution order to reduce systematic timing bias.
        for (int i = 0; i < MEASURED_RUNS; ++i) {
            if (i % 2 == 0) {
                ttOnRuns.push_back(executeSearch(test, depth, true));
                ttOffRuns.push_back(executeSearch(test, depth, false));
            } else {
                ttOffRuns.push_back(executeSearch(test, depth, false));
                ttOnRuns.push_back(executeSearch(test, depth, true));
            }
        }

        const BenchmarkSummary ttOn = summarizeRuns(ttOnRuns);
        const BenchmarkSummary ttOff = summarizeRuns(ttOffRuns);

        const BenchmarkRun& on = ttOn.reference;
        const BenchmarkRun& off = ttOff.reference;

        const bool scoreAgreement = on.score == off.score;
        const bool bestMoveAgreement = on.bestMove == off.bestMove;

        const bool shouldCheckExpectedMove =
            !test.expectedBestMove.empty() &&
            depth >= test.expectedFromDepth;

        const bool expectedMovePassed =
            !shouldCheckExpectedMove ||
            (on.bestMove == test.expectedBestMove &&
             off.bestMove == test.expectedBestMove);

        const double nodeReduction =
            off.nodes > 0
                ? 100.0 *
                      (static_cast<double>(off.nodes) -
                       static_cast<double>(on.nodes)) /
                      static_cast<double>(off.nodes)
                : 0.0;

        const double speedup =
            ttOn.medianMs > 0.0
                ? ttOff.medianMs / ttOn.medianMs
                : 0.0;

        // Exact TT agreement is required only without LMR. With LMR, TT
        // move ordering changes which moves are reduced.
        const BenchmarkRun exactOn = executeSearchWithOptions(
            test, depth, true, true, true, false, LMRPolicy::DISABLED);
        const BenchmarkRun exactOff = executeSearchWithOptions(
            test, depth, false, false, false, false, LMRPolicy::DISABLED);
        const bool exactAgreement = exactOn.score == exactOff.score;

        const bool consistent =
            ttOn.consistent &&
            ttOff.consistent &&
            exactAgreement;

        std::cout
            << std::left
            << std::setw(7) << depth
            << std::setw(11) << on.nodes
            << std::setw(11) << off.nodes
            << std::setw(11) << std::fixed
            << std::setprecision(1) << nodeReduction
            << std::setw(11) << std::fixed
            << std::setprecision(2) << ttOn.medianMs
            << std::setw(11) << std::fixed
            << std::setprecision(2) << ttOff.medianMs
            << std::setw(10) << std::fixed
            << std::setprecision(2) << speedup
            << std::setw(11) << std::fixed
            << std::setprecision(0) << ttOn.nps
            << std::setw(11) << std::fixed
            << std::setprecision(0) << ttOff.nps
            << std::setw(11) << on.ttHits
            << std::setw(11) << on.ttScoreCutoffs
            << std::setw(12)
            << (scoreAgreement ? "AGREE" : "MISMATCH")
            << std::setw(12)
            << (bestMoveAgreement ? "AGREE" : "DIFFER")
            << std::setw(12)
            << (consistent ? "PASS" : "FAIL")
            << (
                !shouldCheckExpectedMove
                    ? (
                        test.expectedBestMove.empty()
                            ? "NOT SET"
                            : "NOT REQUIRED"
                      )
                    : (expectedMovePassed ? "PASS" : "FAIL")
              )
            << '\n';

        if (!ttOn.consistent || !ttOff.consistent) {
            std::cerr
                << "WARNING: Inconsistent repeated runs at depth "
                << depth << " for " << test.name << '\n';
            benchmarkPassed = false;
        }

        if (!exactAgreement) {
            std::cerr
                << "TT CORRECTNESS FAILURE (LMR off) at depth " << depth
                << " for " << test.name
                << ": TT ON = " << exactOn.score
                << ", TT OFF = " << exactOff.score << '\n';
            benchmarkPassed = false;
        }

        if (!scoreAgreement) {
            std::cerr
                << "NOTE: LMR score difference at depth " << depth
                << " for " << test.name
                << ": TT ON = " << on.score
                << ", TT OFF = " << off.score << '\n';
        }

        if (!bestMoveAgreement) {
            std::cerr
                << "NOTE: Best moves differ at depth " << depth
                << " for " << test.name
                << ": TT ON = " << on.bestMove
                << ", TT OFF = " << off.bestMove
                << ". Check whether the moves are equivalent in score.\n";
        }

        if (shouldCheckExpectedMove && !expectedMovePassed) {
            std::cerr
                << "TACTICAL REGRESSION at depth " << depth
                << " for " << test.name
                << ": expected " << test.expectedBestMove
                << ", TT ON = " << on.bestMove
                << ", TT OFF = " << off.bestMove << '\n';
            benchmarkPassed = false;
        }

    }

    return benchmarkPassed;
}


void runTTIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    std::cout << "\n========================================\n"
              << "TT ISOLATION DIAGNOSTIC (LMR DISABLED)\n"
              << "Position: " << test.name << '\n'
              << "Depth: " << depth << '\n'
              << "========================================\n";

    const BenchmarkRun ttOff = executeSearchWithOptions(
        test, depth, false, false, false, false, LMRPolicy::DISABLED
    );

    const BenchmarkRun moveOrderingOnly = executeSearchWithOptions(
        test, depth, true, false, true, false, LMRPolicy::DISABLED
    );

    const BenchmarkRun scoreCutoffsOnly = executeSearchWithOptions(
        test, depth, true, true, false, false, LMRPolicy::DISABLED
    );

    const BenchmarkRun fullTT = executeSearchWithOptions(
        test, depth, true, true, true, false, LMRPolicy::DISABLED
    );

    const BenchmarkRun runs[] = {
        ttOff, moveOrderingOnly, scoreCutoffsOnly, fullTT
    };

    const char* names[] = {
        "TT OFF",
        "TT MOVE ORDERING ONLY",
        "TT SCORE CUTOFFS ONLY",
        "FULL TT"
    };

    for (std::size_t i = 0; i < 4; ++i) {
        std::cout << '\n' << names[i]
                  << "\n  Score: " << runs[i].score
                  << "\n  Best move: " << runs[i].bestMove
                  << "\n  Nodes: " << runs[i].nodes
                  << "\n  TT probes: " << runs[i].ttProbes
                  << "\n  TT hits: " << runs[i].ttHits
                  << "\n  TT score cutoffs: " << runs[i].ttScoreCutoffs
                  << "\n----------------------------------------\n";
    }

    std::cout << "\nScore comparisons against TT OFF:\n"
              << "  Move ordering only: "
              << (moveOrderingOnly.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\n  Score cutoffs only: "
              << (scoreCutoffsOnly.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\n  Full TT: "
              << (fullTT.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\n========================================\n";
}


void runTTWithLMRIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    std::cout << "\n========================================\n"
              << "TT ISOLATION DIAGNOSTIC (LMR ENABLED)\n"
              << "Policy: CURRENT\n"
              << "Position: " << test.name << '\n'
              << "Depth: " << depth << '\n'
              << "========================================\n";

    const BenchmarkRun ttOff = executeSearchWithOptions(
        test, depth, false, false, false, true, LMRPolicy::CURRENT
    );

    const BenchmarkRun moveOrderingOnly = executeSearchWithOptions(
        test, depth, true, false, true, true, LMRPolicy::CURRENT
    );

    const BenchmarkRun scoreCutoffsOnly = executeSearchWithOptions(
        test, depth, true, true, false, true, LMRPolicy::CURRENT
    );

    const BenchmarkRun fullTT = executeSearchWithOptions(
        test, depth, true, true, true, true, LMRPolicy::CURRENT
    );

    const BenchmarkRun runs[] = {
        ttOff, moveOrderingOnly, scoreCutoffsOnly, fullTT
    };

    const char* names[] = {
        "TT OFF",
        "TT MOVE ORDERING ONLY",
        "TT SCORE CUTOFFS ONLY",
        "FULL TT"
    };

    for (std::size_t i = 0; i < 4; ++i) {
        std::cout << '\n' << names[i]
                  << "\n  Score: " << runs[i].score
                  << "\n  Best move: " << runs[i].bestMove
                  << "\n  Nodes: " << runs[i].nodes
                  << "\n  TT probes: " << runs[i].ttProbes
                  << "\n  TT hits: " << runs[i].ttHits
                  << "\n  TT score cutoffs: " << runs[i].ttScoreCutoffs
                  << "\n  LMR attempts: " << runs[i].lmrAttempts
                  << "\n  LMR one-ply reductions: "
                  << runs[i].lmrOnePlyReductions
                  << "\n  LMR two-ply reductions: "
                  << runs[i].lmrTwoPlyReductions
                  << "\n  LMR fail-lows: " << runs[i].lmrFailLows
                  << "\n  LMR reduced-search fail-highs: " << runs[i].lmrResearches
                  << "\n  Full-depth verification score changes: "
                  << runs[i].lmrVerificationScoreChanges
                  << "\n  LMR-triggered full-window PVS researches: "
                  << runs[i].lmrPvsResearches
                  << "\n  Full-window PVS score changes: "
                  << runs[i].lmrPvsScoreChanges
                  << "\n----------------------------------------\n";
    }

    std::cout << "\nScore comparisons against TT OFF:\n"
              << "  Move ordering only: "
              << (moveOrderingOnly.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\n  Score cutoffs only: "
              << (scoreCutoffsOnly.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\n  Full TT: "
              << (fullTT.score == ttOff.score ? "AGREE" : "MISMATCH")
              << "\nBest-move comparisons against TT OFF:\n"
              << "  Move ordering only: "
              << (moveOrderingOnly.bestMove == ttOff.bestMove ? "AGREE" : "DIFFER")
              << "\n  Score cutoffs only: "
              << (scoreCutoffsOnly.bestMove == ttOff.bestMove ? "AGREE" : "DIFFER")
              << "\n  Full TT: "
              << (fullTT.bestMove == ttOff.bestMove ? "AGREE" : "DIFFER")
              << "\n========================================\n";
}


void runLMRHistoryTTOffIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    struct Configuration {
        const char* name;
        bool useLMR;
        bool useHistoryMoveOrdering;
        bool useHistoryUpdates;
    };

    // TT is disabled in every configuration. This isolates the effects of
    // LMR, history-based move ordering, and history-score updates.
    const Configuration configurations[] = {
        {"A: LMR OFF, history ordering OFF, updates OFF",
         false, false, false},
        {"B: LMR ON, history ordering OFF, updates OFF",
         true, false, false},
        {"C: LMR ON, history ordering ON, updates OFF",
         true, true, false},
        {"D: LMR ON, history ordering ON, updates ON",
         true, true, true}
    };

    BenchmarkRun runs[4];

    std::cout << "\n========================================\n"
              << "LMR / HISTORY ISOLATION (TT DISABLED)\n"
              << "Position: " << test.name << '\n'
              << "Depth: " << depth << '\n'
              << "TT: completely disabled in all configurations\n"
              << "========================================\n";

    for (std::size_t i = 0; i < 4; ++i) {
        const Configuration& config = configurations[i];

        runs[i] = executeSearchWithOptions(
            test,
            depth,
            false,  // TT disabled
            false,  // TT score cutoffs disabled
            false,  // TT move ordering disabled
            config.useLMR,
            config.useLMR ? LMRPolicy::CURRENT : LMRPolicy::DISABLED,
            true,   // Master history switch enabled
            config.useHistoryMoveOrdering,
            config.useHistoryUpdates
        );

        std::cout << '\n' << config.name
                  << "\n  Score: " << runs[i].score
                  << "\n  Best move: " << runs[i].bestMove
                  << "\n  Nodes: " << runs[i].nodes
                  << "\n  TT probes: " << runs[i].ttProbes
                  << "\n  TT hits: " << runs[i].ttHits
                  << "\n  LMR attempts: " << runs[i].lmrAttempts
                  << "\n  LMR one-ply reductions: "
                  << runs[i].lmrOnePlyReductions
                  << "\n  LMR two-ply reductions: "
                  << runs[i].lmrTwoPlyReductions
                  << "\n  LMR fail-lows: " << runs[i].lmrFailLows
                  << "\n  LMR reduced-search fail-highs: " << runs[i].lmrResearches
                  << "\n  Full-depth verification score changes: "
                  << runs[i].lmrVerificationScoreChanges
                  << "\n  LMR-triggered full-window PVS researches: "
                  << runs[i].lmrPvsResearches
                  << "\n  Full-window PVS score changes: "
                  << runs[i].lmrPvsScoreChanges
                  << "\n----------------------------------------\n";
    }

    const auto printComparison = [&](std::size_t lhs,
                                     std::size_t rhs,
                                     const char* label) {
        std::cout << "  " << label << ": "
                  << (runs[lhs].score == runs[rhs].score
                          ? "SCORE AGREE" : "SCORE MISMATCH")
                  << ", "
                  << (runs[lhs].bestMove == runs[rhs].bestMove
                          ? "MOVE AGREE" : "MOVE DIFFER")
                  << ", "
                  << (runs[lhs].nodes == runs[rhs].nodes
                          ? "NODES AGREE" : "NODES DIFFER")
                  << '\n';
    };

    std::cout << "\nComparisons:\n";
    printComparison(0, 1, "A vs B (effect of enabling LMR)");
    printComparison(1, 2, "B vs C (effect of history move ordering)");
    printComparison(2, 3, "C vs D (effect of history updates)");

    const bool ttDisabledEverywhere =
        runs[0].ttProbes == 0 && runs[0].ttHits == 0 &&
        runs[1].ttProbes == 0 && runs[1].ttHits == 0 &&
        runs[2].ttProbes == 0 && runs[2].ttHits == 0 &&
        runs[3].ttProbes == 0 && runs[3].ttHits == 0;

    std::cout << "TT-DISABLED CONTROL: "
              << (ttDisabledEverywhere ? "PASS" : "FAIL") << '\n';
    std::cout << "========================================\n";

    if (!ttDisabledEverywhere) {
        throw std::runtime_error(
            "TT statistics were non-zero in TT-disabled LMR/history diagnostic"
        );
    }
}


void runHistoryHeuristicIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    struct Configuration {
        const char* name;
        bool useHistoryMoveOrdering;
        bool useHistoryUpdates;
    };

    const Configuration configurations[] = {
        {"A: ordering ON, updates ON", true, true},
        {"B: ordering OFF, updates ON", false, true},
        {"C: ordering ON, updates OFF", true, false},
        {"D: ordering OFF, updates OFF", false, false}
    };

    // Run both search modes. With LMR disabled, changing move ordering
    // should not change the fixed-depth minimax score. This is the control
    // needed to determine whether the earlier mismatch is LMR-dependent.
    for (const bool useLMR : {false, true}) {
        BenchmarkRun runs[4];

        std::cout << "\n========================================\n"
                  << "HISTORY ORDERING / UPDATE ISOLATION\n"
                  << "Position: " << test.name << '\n'
                  << "Depth: " << depth << '\n'
                  << "TT: enabled; score cutoffs ON; TT move ordering OFF\n"
                  << "LMR: " << (useLMR ? "enabled, CURRENT policy"
                                       : "DISABLED") << '\n'
                  << "========================================\n";

        for (std::size_t i = 0; i < 4; ++i) {
            const Configuration& config = configurations[i];

            runs[i] = executeSearchWithOptions(
                test,
                depth,
                true,   // TT enabled
                true,   // TT score cutoffs enabled
                false,  // TT move ordering disabled
                useLMR,
                useLMR ? LMRPolicy::CURRENT : LMRPolicy::DISABLED,
                true,   // Master history switch enabled
                config.useHistoryMoveOrdering,
                config.useHistoryUpdates
            );

            std::cout << '\n' << config.name
                      << "\n  Score: " << runs[i].score
                      << "\n  Best move: " << runs[i].bestMove
                      << "\n  Nodes: " << runs[i].nodes
                      << "\n  TT hits: " << runs[i].ttHits
                      << "\n  TT score cutoffs: " << runs[i].ttScoreCutoffs
                      << "\n  LMR attempts: " << runs[i].lmrAttempts
                      << "\n  LMR reductions: " << runs[i].lmrReductions
                      << "\n  LMR fail-lows: " << runs[i].lmrFailLows
                      << "\n  LMR researches: " << runs[i].lmrResearches
                      << "\n----------------------------------------\n";
        }

        const auto printComparison = [&](std::size_t lhs, std::size_t rhs,
                                         const char* label) {
            std::cout << "  " << label << ": "
                      << (runs[lhs].score == runs[rhs].score
                              ? "SCORE AGREE" : "SCORE MISMATCH")
                      << ", "
                      << (runs[lhs].bestMove == runs[rhs].bestMove
                              ? "MOVE AGREE" : "MOVE DIFFER")
                      << ", "
                      << (runs[lhs].nodes == runs[rhs].nodes
                              ? "NODES AGREE" : "NODES DIFFER")
                      << '\n';
        };

        std::cout << "\nComparisons:\n";
        printComparison(0, 1,
            "A vs B (effect of reading history scores)");
        printComparison(0, 2,
            "A vs C (effect of writing history scores)");
        printComparison(1, 3,
            "B vs D (updates with history ordering disabled)");
        printComparison(2, 3,
            "C vs D (ordering with updates disabled)");

        if (!useLMR) {
            const bool allScoresAgree =
                runs[0].score == runs[1].score &&
                runs[0].score == runs[2].score &&
                runs[0].score == runs[3].score;

            std::cout << "LMR-OFF SCORE INVARIANCE: "
                      << (allScoresAgree ? "PASS" : "FAIL")
                      << '\n';
        }

        std::cout << "========================================\n";
    }
}


void runLMRFailLowVerificationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    // TT and history ordering are disabled to match the isolated baseline.
    // Shadow searches use copied contexts, so their heuristic updates cannot
    // influence the real search or its final score.
    const BenchmarkRun run = executeSearchWithOptions(
        test,
        depth,
        false,
        false,
        false,
        true,
        LMRPolicy::CURRENT,
        true,
        false,
        false,
        true
    );

    std::cout << "\n========================================\n"
              << "LMR FAIL-LOW SHADOW VERIFICATION (TT DISABLED)\n"
              << "Position: " << test.name << '\n'
              << "Depth: " << depth << '\n'
              << "Main search score: " << run.score << '\n'
              << "Main search best move: " << run.bestMove << '\n'
              << "Main search nodes: " << run.nodes << '\n'
              << "LMR fail-lows: " << run.lmrFailLows << '\n'
              << "Full-depth shadow verifications: "
              << run.lmrFailLowVerifications << '\n'
              << "False fail-lows (full-depth score > alpha): "
              << run.lmrFalseFailLows << '\n'
              << "Additional shadow-search nodes: "
              << run.lmrFailLowVerificationNodes << '\n'
              << "Interpretation: false fail-lows are reduced searches that "
              << "failed low but whose full-depth shadow search beat alpha.\n"
              << "========================================\n";

    std::cout << "\nFALSE FAIL-LOW TRACE DETAILS\n"
              << "RootDepth Ply NodeDepth RootMove Move Index Reduction "
              << "Alpha ReducedScore FullDepthScore Delta\n";

    for (const LMRFailLowTrace& trace : run.lmrFalseFailLowTraces) {
        std::cout << std::setw(9) << trace.rootDepth << ' '
                  << std::setw(3) << trace.ply << ' '
                  << std::setw(9) << trace.nodeDepth << ' '
                  << std::setw(8) << trace.rootMove.toUci() << ' '
                  << std::setw(4) << trace.move.toUci() << ' '
                  << std::setw(5) << trace.moveIndex << ' '
                  << std::setw(9) << trace.reduction << ' '
                  << std::setw(5) << trace.alpha << ' '
                  << std::setw(12) << trace.reducedScore << ' '
                  << std::setw(14) << trace.fullDepthScore << ' '
                  << std::setw(5)
                  << (trace.fullDepthScore - trace.reducedScore)
                  << '\n';
    }

    std::cout << "Total false fail-low traces: "
              << run.lmrFalseFailLowTraces.size() << '\n';

    if (run.lmrFailLowVerifications != run.lmrFailLows) {
        throw std::runtime_error(
            "Not every LMR fail-low received a shadow verification"
        );
    }
}


void runLMRPlyIsolationDiagnostic(const BenchmarkPosition& test) {
    constexpr int depth = 6;

    const BenchmarkRun reference = executeSearchWithOptions(
        test, depth, false, false, false,
        false, LMRPolicy::CURRENT, true, false, false
    );

    const BenchmarkRun current = executeSearchWithOptions(
        test, depth, false, false, false,
        true, LMRPolicy::CURRENT, true, false, false
    );

    const BenchmarkRun ply1Disabled = executeSearchWithOptions(
        test, depth, false, false, false,
        true, LMRPolicy::CURRENT, true, false, false, false, 1
    );

    const BenchmarkRun ply3Disabled = executeSearchWithOptions(
        test, depth, false, false, false,
        true, LMRPolicy::CURRENT, true, false, false, false, 3
    );

    std::cout << "\n========================================\n"
              << "LMR PLY ISOLATION DIAGNOSTIC (TT DISABLED)\n"
              << "Position: " << test.name << '\n'
              << "Depth: " << depth << '\n'
              << "History ordering/updates: OFF\n"
              << "\nConfiguration          Score   BestMove   Nodes      LMR reductions\n";

    const auto printRun = [](const char* label, const BenchmarkRun& run) {
        std::cout << std::left << std::setw(23) << label
                  << std::right << std::setw(6) << run.score << ' '
                  << std::setw(10) << run.bestMove << ' '
                  << std::setw(10) << run.nodes << ' '
                  << std::setw(14) << run.lmrReductions << '\n';
    };

    printRun("LMR disabled (reference)", reference);
    printRun("Current LMR", current);
    printRun("LMR disabled at ply 1", ply1Disabled);
    printRun("LMR disabled at ply 3", ply3Disabled);

    std::cout << "\nComparisons against no-LMR reference:\n"
              << "  Current LMR: "
              << (current.score == reference.score ? "SCORE AGREE" : "SCORE MISMATCH")
              << ", "
              << (current.bestMove == reference.bestMove ? "MOVE AGREE" : "MOVE DIFFER")
              << '\n'
              << "  Ply 1 disabled: "
              << (ply1Disabled.score == reference.score ? "SCORE AGREE" : "SCORE MISMATCH")
              << ", "
              << (ply1Disabled.bestMove == reference.bestMove ? "MOVE AGREE" : "MOVE DIFFER")
              << '\n'
              << "  Ply 3 disabled: "
              << (ply3Disabled.score == reference.score ? "SCORE AGREE" : "SCORE MISMATCH")
              << ", "
              << (ply3Disabled.bestMove == reference.bestMove ? "MOVE AGREE" : "MOVE DIFFER")
              << '\n'
              << "========================================\n";
}

void runLMRPly1ThresholdDiagnostic(
    const std::vector<BenchmarkPosition>& positions
) {
    // This diagnostic keeps TT and history ordering/updates disabled.
    // Only the minimum move index for reductions at ply 1 is varied.
    constexpr int depths[] = {5, 6, 7};
    constexpr int thresholds[] = {3, 5, 7, 9};

    std::cout << "\n========================================\n"
              << "LMR PLY-1 MOVE-INDEX THRESHOLD DIAGNOSTIC\n"
              << "TT: disabled; history ordering/updates: disabled\n"
              << "All plies except ply 1 retain the current LMR policy.\n"
              << "Thresholds are zero-based move indices.\n"
              << "========================================\n";

    for (const BenchmarkPosition& test : positions) {
        std::cout << "\nPosition: " << test.name << '\n';
        std::cout << std::left
                  << std::setw(10) << "Depth"
                  << std::setw(17) << "Configuration"
                  << std::setw(8) << "Score"
                  << std::setw(10) << "BestMove"
                  << std::setw(12) << "Nodes"
                  << std::setw(12) << "LMR reductions"
                  << "vs reference\n";

        for (const int depth : depths) {
            const BenchmarkRun reference = executeSearchWithOptions(
                test,
                depth,
                false, false, false,
                false, LMRPolicy::DISABLED,
                true, false, false
            );

            const auto printRun = [&](
                const char* label,
                const BenchmarkRun& run
            ) {
                const char* comparison =
                    run.score != reference.score ? "SCORE MISMATCH" :
                    run.bestMove != reference.bestMove ? "MOVE DIFFER" :
                    "same";

                std::cout << std::left
                          << std::setw(10) << depth
                          << std::setw(17) << label
                          << std::setw(8) << run.score
                          << std::setw(10) << run.bestMove
                          << std::setw(12) << run.nodes
                          << std::setw(12) << run.lmrReductions
                          << comparison << '\n';
            };

            printRun("no-LMR ref", reference);

            for (const int threshold : thresholds) {
                const BenchmarkRun run = executeSearchWithOptions(
                    test,
                    depth,
                    false, false, false,
                    true, LMRPolicy::CURRENT,
                    true, false, false,
                    false, -1, threshold
                );

                const std::string label = "ply1 >= " +
                    std::to_string(threshold);
                printRun(label.c_str(), run);
            }

            std::cout << "----------------------------------------\n";
        }
    }

    std::cout << "========================================\n";
}


void runLMRExclusivePlyDiagnostic(
    const std::vector<BenchmarkPosition>& positions
) {
    // A: no LMR.
    // B: LMR only at ply 1.
    // C: LMR at every ply except ply 1.
    // D: the existing full LMR policy.
    //
    // TT and history ordering/updates are disabled to isolate the
    // contribution of reductions at each ply.
    constexpr int depths[] = {5, 6, 7};

    std::cout << "\n========================================\n"
              << "LMR EXCLUSIVE-PLY ISOLATION DIAGNOSTIC\n"
              << "TT: disabled; history ordering/updates: disabled\n"
              << "A: no LMR | B: ply-1 only | C: deeper plies only | D: full LMR\n"
              << "========================================\n";

    for (const BenchmarkPosition& test : positions) {
        std::cout << "\nPosition: " << test.name << '\n';
        std::cout << std::left
                  << std::setw(8) << "Depth"
                  << std::setw(22) << "Configuration"
                  << std::setw(8) << "Score"
                  << std::setw(10) << "BestMove"
                  << std::setw(12) << "Nodes"
                  << std::setw(12) << "Reductions"
                  << "vs no-LMR\n";

        for (const int depth : depths) {
            const BenchmarkRun noLMR = executeSearchWithOptions(
                test, depth,
                false, false, false,
                false, LMRPolicy::DISABLED,
                true, false, false
            );

            const BenchmarkRun ply1Only = executeSearchWithOptions(
                test, depth,
                false, false, false,
                true, LMRPolicy::CURRENT,
                true, false, false,
                false, -1, -1, 1
            );

            const BenchmarkRun deeperOnly = executeSearchWithOptions(
                test, depth,
                false, false, false,
                true, LMRPolicy::CURRENT,
                true, false, false,
                false, 1
            );

            const BenchmarkRun fullLMR = executeSearchWithOptions(
                test, depth,
                false, false, false,
                true, LMRPolicy::CURRENT,
                true, false, false
            );

            const auto printRun = [&](
                const char* label,
                const BenchmarkRun& run
            ) {
                const char* comparison =
                    run.score != noLMR.score ? "SCORE MISMATCH" :
                    run.bestMove != noLMR.bestMove ? "MOVE DIFFER" :
                    "same";

                std::cout << std::left
                          << std::setw(8) << depth
                          << std::setw(22) << label
                          << std::setw(8) << run.score
                          << std::setw(10) << run.bestMove
                          << std::setw(12) << run.nodes
                          << std::setw(12) << run.lmrReductions
                          << comparison << '\n';
            };

            printRun("A: no LMR", noLMR);
            printRun("B: ply 1 only", ply1Only);
            printRun("C: deeper only", deeperOnly);
            printRun("D: full LMR", fullLMR);

            std::cout << "----------------------------------------\n";
        }
    }

    std::cout << "========================================\n";
}


int main() {
    const std::vector<BenchmarkPosition> positions = {
        {
            "Starting Position",
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/"
            "RNBQKBNR w KQkq - 0 1"
        },
        {
            "Capture Position",
            "4k3/8/8/3q4/4P3/8/8/4K2R w - - 0 1",
            "e4d5",
            3
        },
        {
            "Promotion Position",
            "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
            "a7a8q",
            2
        },
        {
            "Poisoned Capture",
            "3rk3/8/8/3p4/8/8/8/3QK3 w - - 0 1"
        },
        {
            "X-ray Exchange",
            "3rk3/8/8/R2b4/8/8/8/3QK3 w - - 0 1",
            "a5d5",
            2
        },
        {
            "Quiet Tactical Position",
            "7k/8/5KQ1/8/8/8/8/8 w - - 0 1",
            "g6g7",
            2
        }
    };

    std::cout << "========================================\n";
    std::cout << "       KNIGHTFALL TT ON/OFF BENCHMARK    \n";
    std::cout << "========================================\n";

    std::cout << "Warm-up runs per configuration: "
              << WARMUP_RUNS << '\n';
    std::cout << "Measured runs per configuration: "
              << MEASURED_RUNS << '\n';
    std::cout << "Depth range: "
              << MIN_DEPTH << " - " << MAX_DEPTH << '\n';

    bool allBenchmarksPassed = true;

    try {
        runTTIsolationDiagnostic(positions[0]);

        runTTWithLMRIsolationDiagnostic(positions[0]);
        runHistoryHeuristicIsolationDiagnostic(positions[0]);
        runLMRHistoryTTOffIsolationDiagnostic(positions[0]);
        runLMRFailLowVerificationDiagnostic(positions[0]);
        runLMRPlyIsolationDiagnostic(positions[0]);
        runLMRPly1ThresholdDiagnostic(
            {positions[0], positions[1], positions[2]}
        );
        runLMRExclusivePlyDiagnostic(
            {positions[0], positions[1], positions[2]}
        );
        runRootMoveScoreIsolationDiagnostic(positions[0]);

        runLMRPolicyDiagnostic(positions);

        for (const auto& position : positions) {
            if (!runBenchmark(position)) {
                allBenchmarksPassed = false;
            }
        }
    }
    catch (const std::exception& exception) {
        std::cerr << "\nBenchmark failed: "
                  << exception.what() << '\n';
        return 1;
    }

    std::cout << "\n========================================\n";

    if (allBenchmarksPassed) {
        std::cout << "       BENCHMARK COMPLETED: PASS         \n";
    } else {
        std::cout << "       BENCHMARK COMPLETED: FAIL         \n";
    }

    std::cout << "========================================\n";

    return allBenchmarksPassed ? 0 : 1;
}

