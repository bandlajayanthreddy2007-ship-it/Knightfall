
#include "tuning/pgn.hpp"

#include <zstd.h>

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int MIN_RATING = 1800;
constexpr int MAX_RATING = 2600;

constexpr std::size_t DEFAULT_TARGET = 5000;
constexpr std::uint64_t DEFAULT_SEED = 20261230;

struct Statistics {
    std::uint64_t gamesProcessed = 0;
    std::uint64_t parseFailures = 0;
    std::uint64_t invalidRatings = 0;
    std::uint64_t ratingRejected = 0;
    std::uint64_t botRejected = 0;
    std::uint64_t variantRejected = 0;
    std::uint64_t unratedRejected = 0;
    std::uint64_t timeControlRejected = 0;
    std::uint64_t unfinishedRejected = 0;
    std::uint64_t zeroMoveRejected = 0;
    std::uint64_t eligibleGames = 0;
};

struct SampledGame {
    std::string pgn;
};

bool parseInteger(const std::string& value, int& output) {
    if (value.empty()) {
        return false;
    }

    const char* begin = value.data();
    const char* end = begin + value.size();

    const auto result = std::from_chars(begin, end, output);

    return result.ec == std::errc{} && result.ptr == end;
}

bool getHeaderInteger(
    const knightfall::tuning::PGNGame& game,
    const std::string& key,
    int& value
) {
    const auto it = game.headers.find(key);

    return it != game.headers.end() &&
           parseInteger(it->second, value);
}

std::string getHeader(
    const knightfall::tuning::PGNGame& game,
    const std::string& key
) {
    const auto it = game.headers.find(key);

    if (it == game.headers.end()) {
        return {};
    }

    return it->second;
}

std::string lowerCase(std::string value) {
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return value;
}

bool containsCaseInsensitive(
    const std::string& text,
    const std::string& needle
) {
    return lowerCase(text).find(lowerCase(needle)) !=
           std::string::npos;
}

bool isBot(const knightfall::tuning::PGNGame& game) {
    return getHeader(game, "WhiteTitle") == "BOT" ||
           getHeader(game, "BlackTitle") == "BOT";
}

bool isStandardChess(const knightfall::tuning::PGNGame& game) {
    const std::string variant = getHeader(game, "Variant");

    return variant.empty() ||
           lowerCase(variant) == "standard";
}

bool isRated(const knightfall::tuning::PGNGame& game) {
    const std::string event = getHeader(game, "Event");

    return containsCaseInsensitive(event, "rated");
}

enum class TimeCategory {
    Invalid,
    Rapid,
    Classical,
    Other
};

TimeCategory classifyTimeControl(const std::string& control) {
    if (control.empty() || control == "-") {
        return TimeCategory::Invalid;
    }

    const std::size_t separator = control.find('+');

    int baseSeconds = 0;
    int incrementSeconds = 0;

    if (separator == std::string::npos) {
        if (!parseInteger(control, baseSeconds)) {
            return TimeCategory::Invalid;
        }
    } else {
        if (!parseInteger(
                control.substr(0, separator),
                baseSeconds
            ) ||
            !parseInteger(
                control.substr(separator + 1),
                incrementSeconds
            )) {
            return TimeCategory::Invalid;
        }
    }

    if (baseSeconds <= 0 || incrementSeconds < 0) {
        return TimeCategory::Invalid;
    }

    // Approximate Lichess game-duration classification:
    // base time + 40 moves of increment.
    const std::int64_t estimatedDuration =
        static_cast<std::int64_t>(baseSeconds) +
        40LL * incrementSeconds;

    if (estimatedDuration >= 480 &&
        estimatedDuration < 1500) {
        return TimeCategory::Rapid;
    }

    if (estimatedDuration >= 1500) {
        return TimeCategory::Classical;
    }

    return TimeCategory::Other;
}

bool hasSupportedResult(const std::string& result) {
    return result == "1-0" ||
           result == "0-1" ||
           result == "1/2-1/2";
}

bool isEligible(
    const knightfall::tuning::PGNGame& game,
    Statistics& stats
) {
    int whiteRating = 0;
    int blackRating = 0;

    if (!getHeaderInteger(game, "WhiteElo", whiteRating) ||
        !getHeaderInteger(game, "BlackElo", blackRating)) {
        ++stats.invalidRatings;
        return false;
    }

    if (whiteRating < MIN_RATING ||
        whiteRating > MAX_RATING ||
        blackRating < MIN_RATING ||
        blackRating > MAX_RATING) {
        ++stats.ratingRejected;
        return false;
    }

    if (isBot(game)) {
        ++stats.botRejected;
        return false;
    }

    if (!isStandardChess(game)) {
        ++stats.variantRejected;
        return false;
    }

    if (!isRated(game)) {
        ++stats.unratedRejected;
        return false;
    }

    const TimeCategory category =
        classifyTimeControl(getHeader(game, "TimeControl"));

    if (category != TimeCategory::Rapid &&
        category != TimeCategory::Classical) {
        ++stats.timeControlRejected;
        return false;
    }

    if (!hasSupportedResult(game.result)) {
        ++stats.unfinishedRejected;
        return false;
    }

    if (game.moves.empty()) {
        ++stats.zeroMoveRejected;
        return false;
    }

    return true;
}

class StreamingCollector {
public:
    StreamingCollector(
        std::size_t target,
        std::uint64_t seed
    )
        : target_(target),
          random_(seed) {
        reservoir_.reserve(target_);
    }

    bool processGame(
        const std::string& rawPGN,
        Statistics& stats
    ) {
        if (rawPGN.empty()) {
            return true;
        }

        ++stats.gamesProcessed;

        const auto parsed =
            knightfall::tuning::parsePGN(rawPGN);

        if (!parsed.errors.empty() ||
            parsed.games.size() != 1) {
            ++stats.parseFailures;
            return true;
        }

        const auto& game = parsed.games.front();

        if (!isEligible(game, stats)) {
            return true;
        }

        ++stats.eligibleGames;

        SampledGame sample;
        sample.pgn = rawPGN;

        if (reservoir_.size() < target_) {
            reservoir_.push_back(std::move(sample));
            return true;
        }

        std::uniform_int_distribution<std::uint64_t> distribution(
            0,
            stats.eligibleGames - 1
        );

        const std::uint64_t index = distribution(random_);

        if (index < target_) {
            reservoir_[static_cast<std::size_t>(index)] =
                std::move(sample);
        }

        return true;
    }

    bool writeOutput(const std::string& outputPath) const {
        std::ofstream output(outputPath);

        if (!output) {
            std::cerr << "Unable to open output file: "
                      << outputPath << '\n';
            return false;
        }

        for (const SampledGame& game : reservoir_) {
            output << game.pgn;

            if (game.pgn.empty() ||
                game.pgn.back() != '\n') {
                output << '\n';
            }

            output << '\n';
        }

        output.flush();

        if (!output) {
            std::cerr << "Error while writing output PGN.\n";
            return false;
        }

        return true;
    }

    std::size_t sampledCount() const {
        return reservoir_.size();
    }

private:
    std::size_t target_;
    std::mt19937_64 random_;
    std::vector<SampledGame> reservoir_;
};

std::string trimCarriageReturn(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    return line;
}

bool isHeaderLine(const std::string& line) {
    std::size_t index = 0;

    while (index < line.size() &&
           std::isspace(
               static_cast<unsigned char>(line[index])
           )) {
        ++index;
    }

    return index < line.size() && line[index] == '[';
}

bool isNonWhitespace(const std::string& line) {
    return std::any_of(
        line.begin(),
        line.end(),
        [](unsigned char c) {
            return !std::isspace(c);
        }
    );
}

class PGNStreamProcessor {
public:
    explicit PGNStreamProcessor(StreamingCollector& collector)
        : collector_(collector) {}

    bool consumeLine(
        const std::string& rawLine,
        Statistics& stats
    ) {
        const std::string line = trimCarriageReturn(rawLine);

        const bool header = isHeaderLine(line);

        // A new header after movetext starts a new game.
        if (header && hasMovetext_) {
            if (!finishCurrentGame(stats)) {
                return false;
            }
        }

        if (!line.empty() && !header &&
            isNonWhitespace(line)) {
            hasMovetext_ = true;
        }

        currentGame_ += line;
        currentGame_ += '\n';

        return true;
    }

    bool finish(Statistics& stats) {
        return finishCurrentGame(stats);
    }

private:
    bool finishCurrentGame(Statistics& stats) {
        if (currentGame_.empty()) {
            hasMovetext_ = false;
            return true;
        }

        const bool success =
            collector_.processGame(currentGame_, stats);

        currentGame_.clear();
        hasMovetext_ = false;

        return success;
    }

    StreamingCollector& collector_;
    std::string currentGame_;
    bool hasMovetext_ = false;
};

class ZstdPGNReader {
public:
    ZstdPGNReader(
        const std::string& inputPath,
        PGNStreamProcessor& processor,
        Statistics& stats
    )
        : inputPath_(inputPath),
          processor_(processor),
          stats_(stats) {}

    bool run() {
        std::ifstream input(inputPath_, std::ios::binary);

        if (!input) {
            std::cerr << "Unable to open archive: "
                      << inputPath_ << '\n';
            return false;
        }

        ZSTD_DStream* stream = ZSTD_createDStream();

        if (stream == nullptr) {
            std::cerr << "Unable to create Zstandard stream.\n";
            return false;
        }

        const std::size_t initResult =
            ZSTD_initDStream(stream);

        if (ZSTD_isError(initResult)) {
            std::cerr << "Zstandard initialization failed: "
                      << ZSTD_getErrorName(initResult) << '\n';
            ZSTD_freeDStream(stream);
            return false;
        }

        std::vector<char> inputBuffer(128 * 1024);
        std::vector<char> outputBuffer(256 * 1024);

        std::string lineBuffer;

        bool sawInput = false;
        std::size_t lastRemaining = 1;

        bool success = true;

        while (input) {
            input.read(
                inputBuffer.data(),
                static_cast<std::streamsize>(inputBuffer.size())
            );

            const std::streamsize bytesRead = input.gcount();

            if (bytesRead <= 0) {
                break;
            }

            sawInput = true;

            ZSTD_inBuffer in{
                inputBuffer.data(),
                static_cast<std::size_t>(bytesRead),
                0
            };

            while (in.pos < in.size) {
                ZSTD_outBuffer out{
                    outputBuffer.data(),
                    outputBuffer.size(),
                    0
                };

                lastRemaining =
                    ZSTD_decompressStream(
                        stream,
                        &out,
                        &in
                    );

                if (ZSTD_isError(lastRemaining)) {
                    std::cerr
                        << "Decompression failure: "
                        << ZSTD_getErrorName(lastRemaining)
                        << '\n';

                    success = false;
                    break;
                }

                if (!processOutput(
                        outputBuffer.data(),
                        out.pos,
                        lineBuffer
                    )) {
                    success = false;
                    break;
                }
            }

            if (!success) {
                break;
            }

            if (input.bad()) {
                success = false;
                std::cerr << "Input file read failure.\n";
                break;
            }
        }

        if (success && input.bad()) {
            success = false;
            std::cerr << "Input file read failure.\n";
        }

        // A completed Zstandard frame must return zero.
        if (success && (!sawInput || lastRemaining != 0)) {
            success = false;
            std::cerr
                << "Archive ended before the Zstandard frame "
                << "was fully verified.\n";
        }

        if (success && !lineBuffer.empty()) {
            success = processor_.consumeLine(
                lineBuffer,
                stats_
            );
        }

        if (success) {
            success = processor_.finish(stats_);
        }

        ZSTD_freeDStream(stream);

        return success;
    }

private:
    bool processOutput(
        const char* data,
        std::size_t size,
        std::string& lineBuffer
    ) {
        lineBuffer.append(data, size);

        std::size_t start = 0;

        while (true) {
            const std::size_t newline =
                lineBuffer.find('\n', start);

            if (newline == std::string::npos) {
                break;
            }

            const std::string line =
                lineBuffer.substr(start, newline - start);

            if (!processor_.consumeLine(line, stats_)) {
                return false;
            }

            start = newline + 1;
        }

        if (start > 0) {
            lineBuffer.erase(0, start);
        }

        return true;
    }

    std::string inputPath_;
    PGNStreamProcessor& processor_;
    Statistics& stats_;
};

void printStatistics(
    const Statistics& stats,
    const StreamingCollector& collector
) {
    std::cout
        << "\n========== COLLECTION SUMMARY ==========\n"
        << "Games processed:       " << stats.gamesProcessed << '\n'
        << "Parse failures:        " << stats.parseFailures << '\n'
        << "Invalid ratings:       " << stats.invalidRatings << '\n'
        << "Rating rejected:       " << stats.ratingRejected << '\n'
        << "Bots rejected:         " << stats.botRejected << '\n'
        << "Variants rejected:     " << stats.variantRejected << '\n'
        << "Unrated rejected:      " << stats.unratedRejected << '\n'
        << "Time control rejected: " << stats.timeControlRejected << '\n'
        << "Unfinished rejected:   " << stats.unfinishedRejected << '\n'
        << "Zero-move rejected:    " << stats.zeroMoveRejected << '\n'
        << "Eligible games:        " << stats.eligibleGames << '\n'
        << "Sampled games:         " << collector.sampledCount() << '\n'
        << "========================================\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 5) {
        std::cerr
            << "Usage: lichess_collector <input.pgn.zst> "
            << "<output.pgn> [target_games] [seed]\n";

        return 1;
    }

    const std::string inputPath = argv[1];
    const std::string outputPath = argv[2];

    std::size_t target = DEFAULT_TARGET;
    std::uint64_t seed = DEFAULT_SEED;

    try {
        if (argc >= 4) {
            target = std::stoull(argv[3]);
        }

        if (argc >= 5) {
            seed = std::stoull(argv[4]);
        }
    } catch (...) {
        std::cerr << "Invalid target or random seed.\n";
        return 1;
    }

    if (target == 0) {
        std::cerr << "Target must be greater than zero.\n";
        return 1;
    }

    if (!std::filesystem::exists(inputPath)) {
        std::cerr << "Input archive does not exist.\n";
        return 1;
    }

    if (std::filesystem::exists(outputPath)) {
        std::cerr
            << "Output already exists: " << outputPath << '\n'
            << "Choose a new output path to avoid overwriting data.\n";

        return 2;
    }

    std::cout
        << "Lichess streaming collector\n"
        << "Input: " << inputPath << '\n'
        << "Output: " << outputPath << '\n'
        << "Target games: " << target << '\n'
        << "Random seed: " << seed << '\n'
        << "Rating range: " << MIN_RATING
        << "-" << MAX_RATING << '\n'
        << "Starting full archive scan...\n\n";

    Statistics stats;

    StreamingCollector collector(target, seed);
    PGNStreamProcessor processor(collector);

    ZstdPGNReader reader(
        inputPath,
        processor,
        stats
    );

    if (!reader.run()) {
        std::cerr
            << "\nCollection aborted. "
            << "No output PGN was written.\n";

        printStatistics(stats, collector);
        return 3;
    }

    printStatistics(stats, collector);

    if (collector.sampledCount() != target) {
        std::cerr
            << "\nWarning: fewer eligible games than requested.\n";
    }

    if (!collector.writeOutput(outputPath)) {
        return 4;
    }

    std::cout
        << "\nCollection completed successfully.\n"
        << "Output written to: " << outputPath << '\n';

    return 0;
}
