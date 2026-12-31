#include "core/search.hpp"
#include "core/fen.hpp"
#include "core/position.hpp"
#include "core/zobrist.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#ifndef KNIGHTFALL_COMPILER_ID
#define KNIGHTFALL_COMPILER_ID "unknown"
#endif

#ifndef KNIGHTFALL_COMPILER_VERSION
#define KNIGHTFALL_COMPILER_VERSION "unknown"
#endif

#ifndef KNIGHTFALL_BUILD_TYPE
#define KNIGHTFALL_BUILD_TYPE "unspecified"
#endif

using namespace knightfall;

namespace {

struct BenchmarkPosition {
    std::string name;
    std::string fen;
    std::string expectedBestMove;
    int expectedFromDepth = 2;
};

struct BenchmarkRun {
    int score = 0;
    std::string bestMove = "None";
    std::uint64_t nodes = 0;
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t ttScoreCutoffs = 0;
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
constexpr bool USE_TRANSPOSITION_TABLE = true;
constexpr const char* DEFAULT_CSV_PATH = "benchmark_results.csv";

BenchmarkRun executeSearch(const BenchmarkPosition& test, int depth) {
    Position position;
    if (!parseFEN(test.fen, position)) {
        throw std::runtime_error("Failed to parse FEN: " + test.name);
    }

    RepetitionHistory history;
    history.push(position.zobristHash);

    const auto start = std::chrono::steady_clock::now();
    const SearchResult result = searchBestMove(
        position,
        history,
        depth,
        USE_TRANSPOSITION_TABLE
    );
    const auto end = std::chrono::steady_clock::now();

    if (!result.validHistory) {
        throw std::runtime_error(
            "Search rejected valid benchmark history: " + test.name
        );
    }

    BenchmarkRun run;
    run.score = result.score;
    run.nodes = result.nodesSearched;
    run.ttProbes = result.ttProbes;
    run.ttHits = result.ttHits;
    run.ttScoreCutoffs = result.ttScoreCutoffs;
    if (result.bestMove.has_value()) {
        run.bestMove = result.bestMove->toUci();
    }
    run.elapsedMs = std::chrono::duration<double, std::milli>(
        end - start
    ).count();

    if (!USE_TRANSPOSITION_TABLE &&
        (run.ttProbes != 0 || run.ttHits != 0 || run.ttScoreCutoffs != 0)) {
        throw std::runtime_error("TT statistics were non-zero with TT disabled");
    }

    return run;
}

bool sameSearchResult(const BenchmarkRun& lhs, const BenchmarkRun& rhs) {
    return lhs.score == rhs.score &&
           lhs.bestMove == rhs.bestMove &&
           lhs.nodes == rhs.nodes &&
           lhs.ttProbes == rhs.ttProbes &&
           lhs.ttHits == rhs.ttHits &&
           lhs.ttScoreCutoffs == rhs.ttScoreCutoffs;
}

BenchmarkSummary summarizeRuns(const std::vector<BenchmarkRun>& runs) {
    if (runs.empty()) {
        throw std::runtime_error("Cannot summarize an empty benchmark");
    }

    BenchmarkSummary summary;
    summary.reference = runs.front();

    std::vector<double> times;
    times.reserve(runs.size());
    for (const BenchmarkRun& run : runs) {
        summary.consistent = summary.consistent &&
                             sameSearchResult(summary.reference, run);
        times.push_back(run.elapsedMs);
    }

    std::sort(times.begin(), times.end());
    const std::size_t middle = times.size() / 2;
    summary.medianMs = times[middle];
    summary.nps = summary.medianMs > 0.0
        ? static_cast<double>(summary.reference.nodes) /
              (summary.medianMs / 1000.0)
        : 0.0;
    return summary;
}

std::string csvEscape(const std::string& value) {
    std::string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

void writeCsvHeader(std::ofstream& csv) {
    csv << "compiler_id,compiler_version,build_type,hardware_threads,"
           "tt_enabled,lmr_enabled,min_depth,max_depth,warmup_runs,measured_runs,"
           "position,depth,score,best_move,nodes,tt_probes,tt_hits,"
           "tt_score_cutoffs,median_ms,nps,consistent,expected_move,expected_move_check\n";
}

void writeCsvRow(
    std::ofstream& csv,
    const BenchmarkPosition& test,
    int depth,
    const BenchmarkSummary& summary,
    bool expectedMoveCheck
) {
    const BenchmarkRun& run = summary.reference;
    csv << csvEscape(KNIGHTFALL_COMPILER_ID) << ','
        << csvEscape(KNIGHTFALL_COMPILER_VERSION) << ','
        << csvEscape(KNIGHTFALL_BUILD_TYPE) << ','
        << std::thread::hardware_concurrency() << ','
        << (USE_TRANSPOSITION_TABLE ? "true" : "false") << ','
        << "true," << MIN_DEPTH << ',' << MAX_DEPTH << ','
        << WARMUP_RUNS << ',' << MEASURED_RUNS << ','
        << csvEscape(test.name) << ',' << depth << ','
        << run.score << ',' << csvEscape(run.bestMove) << ','
        << run.nodes << ',' << run.ttProbes << ',' << run.ttHits << ','
        << run.ttScoreCutoffs << ',' << std::fixed << std::setprecision(3)
        << summary.medianMs << ',' << std::setprecision(0) << summary.nps << ','
        << (summary.consistent ? "true" : "false") << ','
        << csvEscape(test.expectedBestMove) << ','
        << (expectedMoveCheck ? "true" : "false") << '\n';
}

bool runBenchmark(const BenchmarkPosition& test, std::ofstream& csv) {
    bool passed = true;

    std::cout << "\nPosition: " << test.name << '\n'
              << "Depth  Score  Best move  Nodes       Median ms  NPS       "
                 "TT hits  TT cutoffs  Repeatability  Expected\n";

    for (int depth = MIN_DEPTH; depth <= MAX_DEPTH; ++depth) {
        for (int warmup = 0; warmup < WARMUP_RUNS; ++warmup) {
            (void)executeSearch(test, depth);
        }

        std::vector<BenchmarkRun> runs;
        runs.reserve(MEASURED_RUNS);
        for (int measured = 0; measured < MEASURED_RUNS; ++measured) {
            runs.push_back(executeSearch(test, depth));
        }

        const BenchmarkSummary summary = summarizeRuns(runs);
        const BenchmarkRun& run = summary.reference;
        const bool shouldCheckExpected = !test.expectedBestMove.empty() &&
                                         depth >= test.expectedFromDepth;
        const bool expectedPassed = !shouldCheckExpected ||
                                    run.bestMove == test.expectedBestMove;

        std::cout << std::left
                  << std::setw(7) << depth
                  << std::setw(7) << run.score
                  << std::setw(11) << run.bestMove
                  << std::setw(12) << run.nodes
                  << std::setw(11) << std::fixed << std::setprecision(3)
                  << summary.medianMs
                  << std::setw(10) << std::setprecision(0) << summary.nps
                  << std::setw(9) << run.ttHits
                  << std::setw(12) << run.ttScoreCutoffs
                  << std::setw(15) << (summary.consistent ? "PASS" : "FAIL")
                  << (shouldCheckExpected
                          ? (expectedPassed ? "PASS" : "FAIL")
                          : "N/A")
                  << '\n';

        writeCsvRow(csv, test, depth, summary, shouldCheckExpected);

        if (!summary.consistent) {
            std::cerr << "ERROR: Repeated search results differ for "
                      << test.name << " at depth " << depth << '\n';
            passed = false;
        }
        if (!expectedPassed) {
            std::cerr << "ERROR: Expected best move " << test.expectedBestMove
                      << " for " << test.name << " at depth " << depth
                      << ", got " << run.bestMove << '\n';
            passed = false;
        }
    }

    return passed;
}

} // namespace

int main(int argc, char* argv[]) {
    const std::string csvPath = argc > 1 ? argv[1] : DEFAULT_CSV_PATH;
    if (argc > 2) {
        std::cerr << "Usage: benchmark_search [output.csv]\n";
        return 2;
    }

    const std::vector<BenchmarkPosition> positions = {
        {
            "Starting Position",
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/"
            "RNBQKBNR w KQkq - 0 1",
            "",
            2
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
            "3rk3/8/8/3p4/8/8/8/3QK3 w - - 0 1",
            "",
            2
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

    std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
    if (!csv) {
        std::cerr << "Failed to open CSV output: " << csvPath << '\n';
        return 1;
    }
    writeCsvHeader(csv);

    std::cout << "========================================\n"
              << "       KNIGHTFALL SEARCH BENCHMARK       \n"
              << "========================================\n"
              << "Compiler: " << KNIGHTFALL_COMPILER_ID << ' '
              << KNIGHTFALL_COMPILER_VERSION << '\n'
              << "Build type: " << KNIGHTFALL_BUILD_TYPE << '\n'
              << "Hardware threads reported: "
              << std::thread::hardware_concurrency() << '\n'
              << "TT: enabled | LMR: enabled (current default policy)\n"
              << "Depth range: " << MIN_DEPTH << " - " << MAX_DEPTH << '\n'
              << "Warm-up runs: " << WARMUP_RUNS
              << " | Measured runs: " << MEASURED_RUNS << '\n'
              << "CSV output: " << csvPath << "\n";

    bool allPassed = true;
    try {
        for (const BenchmarkPosition& position : positions) {
            if (!runBenchmark(position, csv)) {
                allPassed = false;
            }
        }
    } catch (const std::exception& exception) {
        std::cerr << "\nBenchmark failed: " << exception.what() << '\n';
        return 1;
    }

    csv.flush();
    if (!csv) {
        std::cerr << "Failed while writing CSV output: " << csvPath << '\n';
        return 1;
    }

    std::cout << "\n========================================\n"
              << (allPassed ? "BENCHMARK COMPLETED: PASS\n"
                            : "BENCHMARK COMPLETED: FAIL\n")
              << "========================================\n";
    return allPassed ? 0 : 1;
}
