
#include "tuning/dataset.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace knightfall::tuning;

namespace {

const std::string TEST_FILE = "/tmp/knightfall_dataset_test.csv";

bool approximatelyEqual(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

void testCSVRoundTrip() {
    const std::vector<PositionSample> original = {
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
         1.0, 0, 0},
        {"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
         0.5, 1, 1},
        {"4k3/8/8/8/8/8/8/4K3 w - - 0 1",
         0.0, 2, 12}
    };

    std::string error;

    assert(writeDatasetCSV(TEST_FILE, original, &error));

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(loaded.success());
    assert(loaded.samples.size() == original.size());

    for (std::size_t i = 0; i < original.size(); ++i) {
        assert(loaded.samples[i].fen == original[i].fen);
        assert(approximatelyEqual(
            loaded.samples[i].target,
            original[i].target
        ));
        assert(loaded.samples[i].gameIndex == original[i].gameIndex);
        assert(loaded.samples[i].ply == original[i].ply);
    }

    std::remove(TEST_FILE.c_str());
}

void testQuotedFENRoundTrip() {
    const std::vector<PositionSample> original = {
        {"position with a \"quoted\" value, for CSV testing",
         0.5, 4, 7}
    };

    assert(writeDatasetCSV(TEST_FILE, original));

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(loaded.success());
    assert(loaded.samples.size() == 1);
    assert(loaded.samples[0].fen == original[0].fen);

    std::remove(TEST_FILE.c_str());
}

void testInvalidHeader() {
    {
        std::ofstream file(TEST_FILE);
        file << "wrong,header,format,here\n";
    }

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(!loaded.success());
    assert(loaded.samples.empty());

    std::remove(TEST_FILE.c_str());
}

void testInvalidTarget() {
    {
        std::ofstream file(TEST_FILE);
        file << "fen,target,game_index,ply\n";
        file << "\"some fen\",0.7,0,1\n";
    }

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(!loaded.success());
    assert(loaded.samples.empty());

    std::remove(TEST_FILE.c_str());
}

void testMalformedRow() {
    {
        std::ofstream file(TEST_FILE);
        file << "fen,target,game_index,ply\n";
        file << "\"some fen\",1.0,0\n";
    }

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(!loaded.success());
    assert(loaded.samples.empty());

    std::remove(TEST_FILE.c_str());
}

void testInvalidNumericFields() {
    {
        std::ofstream file(TEST_FILE);
        file << "fen,target,game_index,ply\n";
        file << "\"some fen\",1.0,abc,1\n";
    }

    const DatasetResult loaded = readDatasetCSV(TEST_FILE);

    assert(!loaded.success());
    assert(loaded.samples.empty());

    std::remove(TEST_FILE.c_str());
}

void testMissingFile() {
    const DatasetResult loaded =
        readDatasetCSV("/tmp/knightfall_file_that_does_not_exist.csv");

    assert(!loaded.success());
    assert(loaded.samples.empty());
}

void testInvalidSampleCannotBeWritten() {
    const std::vector<PositionSample> invalid = {
        {"some fen", 0.7, 0, 1}
    };

    std::string error;

    assert(!writeDatasetCSV(TEST_FILE, invalid, &error));
    assert(!error.empty());

    std::remove(TEST_FILE.c_str());
}

} // namespace

int main() {
    testCSVRoundTrip();
    testQuotedFENRoundTrip();
    testInvalidHeader();
    testInvalidTarget();
    testMalformedRow();
    testInvalidNumericFields();
    testMissingFile();
    testInvalidSampleCannotBeWritten();

    std::cout << "All dataset CSV tests passed!\n";
    return 0;
}