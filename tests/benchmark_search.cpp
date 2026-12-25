#include "core/search.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"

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
    LMRPolicy lmrPolicy = LMRPolicy::CURRENT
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
        lmrPolicy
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

