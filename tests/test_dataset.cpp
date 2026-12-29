
#include "tuning/dataset.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace knightfall::tuning;

namespace {

bool approximatelyEqual(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

ReplayedGame makeGame(
    const std::string& result,
    const std::string& initialFEN,
    const std::vector<std::string>& positions
) {
    ReplayedGame game;
    game.result = result;
    game.initialFEN = initialFEN;
    game.positions = positions;
    return game;
}

void testWhiteWinTarget() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "1-0",
        "initial",
        {"after1", "after2"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(dataset.success());
    assert(dataset.samples.size() == 3);

    for (const PositionSample& sample : dataset.samples) {
        assert(approximatelyEqual(sample.target, 1.0));
    }

    assert(dataset.samples[0].fen == "initial");
    assert(dataset.samples[0].ply == 0);
    assert(dataset.samples[1].fen == "after1");
    assert(dataset.samples[1].ply == 1);
    assert(dataset.samples[2].fen == "after2");
    assert(dataset.samples[2].ply == 2);
}

void testBlackWinTarget() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "0-1",
        "initial",
        {"after1"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(dataset.success());
    assert(dataset.samples.size() == 2);

    for (const PositionSample& sample : dataset.samples) {
        assert(approximatelyEqual(sample.target, 0.0));
    }
}

void testDrawTarget() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "1/2-1/2",
        "initial",
        {"after1"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(dataset.success());
    assert(dataset.samples.size() == 2);

    for (const PositionSample& sample : dataset.samples) {
        assert(approximatelyEqual(sample.target, 0.5));
    }
}

void testExcludeInitialPosition() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "1-0",
        "initial",
        {"after1", "after2"}
    ));

    const DatasetResult dataset =
        extractPositionDataset(replay, false);

    assert(dataset.success());
    assert(dataset.samples.size() == 2);
    assert(dataset.samples[0].fen == "after1");
    assert(dataset.samples[0].ply == 1);
    assert(dataset.samples[1].fen == "after2");
    assert(dataset.samples[1].ply == 2);
}

void testUnfinishedGameIsSkipped() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "*",
        "initial",
        {"after1", "after2"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(dataset.success());
    assert(dataset.samples.empty());
    assert(dataset.skippedUnfinishedGames == 1);
}

void testMultipleGamesPreserveMetadata() {
    ReplayResult replay;

    replay.games.push_back(makeGame(
        "1-0", "game1_initial", {"game1_after1"}
    ));

    replay.games.push_back(makeGame(
        "0-1", "game2_initial", {"game2_after1", "game2_after2"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(dataset.success());
    assert(dataset.samples.size() == 5);

    assert(dataset.samples[0].gameIndex == 0);
    assert(dataset.samples[1].gameIndex == 0);

    assert(dataset.samples[2].gameIndex == 1);
    assert(dataset.samples[3].gameIndex == 1);
    assert(dataset.samples[4].gameIndex == 1);

    assert(approximatelyEqual(dataset.samples[0].target, 1.0));
    assert(approximatelyEqual(dataset.samples[2].target, 0.0));
}

void testInvalidResultIsRejected() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "invalid",
        "initial",
        {"after1"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(!dataset.success());
    assert(!dataset.errors.empty());
    assert(dataset.samples.empty());
}

void testFailedReplayIsRejected() {
    ReplayResult replay;
    replay.errors.push_back("Replay failed.");

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(!dataset.success());
    assert(dataset.samples.empty());
    assert(dataset.errors.size() == 1);
}

void testEmptyFENIsRejected() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "1-0",
        "initial",
        {"after1", ""}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(!dataset.success());
    assert(dataset.samples.empty());
}

void testEmptyInitialFENIsRejected() {
    ReplayResult replay;
    replay.games.push_back(makeGame(
        "1-0",
        "",
        {"after1"}
    ));

    const DatasetResult dataset = extractPositionDataset(replay);

    assert(!dataset.success());
    assert(dataset.samples.empty());
}

} // namespace

int main() {
    testWhiteWinTarget();
    testBlackWinTarget();
    testDrawTarget();
    testExcludeInitialPosition();
    testUnfinishedGameIsSkipped();
    testMultipleGamesPreserveMetadata();
    testInvalidResultIsRejected();
    testFailedReplayIsRejected();
    testEmptyFENIsRejected();
    testEmptyInitialFENIsRejected();

    std::cout << "All dataset extraction tests passed!\n";
    return 0;
}
