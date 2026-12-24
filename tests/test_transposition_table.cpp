#include "core/transposition_table.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <optional>

using namespace knightfall;

int main() {

    TranspositionTable table(1);

    // --------------------------------------------------------
    // Test 1: Basic storage and retrieval
    // --------------------------------------------------------

    constexpr std::uint64_t key1 = 123456789ULL;

    table.store(
        key1,
        6,
        42,
        BoundType::EXACT,
        std::nullopt,
        0,
        0
    );

    const TTEntry* entry = table.probe(key1);

    assert(entry != nullptr);
    assert(entry->key == key1);
    assert(entry->depth == 6);
    assert(entry->score == 42);
    assert(entry->bound == BoundType::EXACT);
    assert(entry->halfmoveClock == 0);


    // --------------------------------------------------------
    // Test 2: Unknown key must not produce a false match
    // --------------------------------------------------------

    assert(table.probe(key1 + 1) == nullptr);


    // --------------------------------------------------------
    // Test 3: Index collision and depth-preferred replacement
    // --------------------------------------------------------

    const std::uint64_t collisionKey =
        key1 + static_cast<std::uint64_t>(table.capacity());

    table.store(
        collisionKey,
        4,
        100,
        BoundType::EXACT,
        std::nullopt,
        0,
        0
    );

    assert(table.probe(key1) != nullptr);
    assert(table.probe(collisionKey) == nullptr);

    table.store(
        collisionKey,
        8,
        100,
        BoundType::EXACT,
        std::nullopt,
        0,
        0
    );

    assert(table.probe(key1) == nullptr);
    assert(table.probe(collisionKey) != nullptr);


    // --------------------------------------------------------
    // Test 4: Mate score normalization at the same ply
    // --------------------------------------------------------

    constexpr int mateScore = 29'990;
    constexpr int ply = 5;

    const int storedMateScore =
        scoreToTT(mateScore, ply);

    assert(storedMateScore == 29'995);

    assert(
        scoreFromTT(storedMateScore, ply)
        == mateScore
    );

    constexpr int negativeMateScore = -29'990;

    const int storedNegativeMate =
        scoreToTT(negativeMateScore, ply);

    assert(storedNegativeMate == -29'995);

    assert(
        scoreFromTT(storedNegativeMate, ply)
        == negativeMateScore
    );


    // --------------------------------------------------------
    // Test 5: Ordinary evaluation scores remain unchanged
    // --------------------------------------------------------

    constexpr int evaluationScore = 137;

    assert(scoreToTT(evaluationScore, ply) == evaluationScore);
    assert(scoreFromTT(evaluationScore, ply) == evaluationScore);


    // --------------------------------------------------------
    // Test 6: Bound types are stored correctly
    // --------------------------------------------------------

    table.clear();

    table.store(
        key1,
        5,
        120,
        BoundType::LOWERBOUND,
        std::nullopt,
        10,
        2
    );

    entry = table.probe(key1);

    assert(entry != nullptr);
    assert(entry->bound == BoundType::LOWERBOUND);
    assert(entry->score == 120);
    assert(entry->halfmoveClock == 10);

    // Upper bound.
    table.store(
        key1,
        5,
        -120,
        BoundType::UPPERBOUND,
        std::nullopt,
        10,
        2
    );

    entry = table.probe(key1);

    assert(entry != nullptr);
    assert(entry->bound == BoundType::UPPERBOUND);
    assert(entry->score == -120);


    // --------------------------------------------------------
    // Test 7: Deeper same-key entries are preserved
    // --------------------------------------------------------

    table.store(
        key1,
        8,
        250,
        BoundType::EXACT,
        std::nullopt,
        10,
        0
    );

    // Shallower non-exact result must not replace it.
    table.store(
        key1,
        4,
        100,
        BoundType::LOWERBOUND,
        std::nullopt,
        10,
        0
    );

    entry = table.probe(key1);

    assert(entry != nullptr);
    assert(entry->depth == 8);
    assert(entry->score == 250);
    assert(entry->bound == BoundType::EXACT);


    // --------------------------------------------------------
    // Test 8: Halfmove clock metadata
    // --------------------------------------------------------

    table.store(
        key1,
        8,
        250,
        BoundType::EXACT,
        std::nullopt,
        75,
        0
    );

    entry = table.probe(key1);

    assert(entry != nullptr);
    assert(entry->halfmoveClock == 75);


    // --------------------------------------------------------
    // Test 9: Clear table
    // --------------------------------------------------------

    table.clear();

    assert(table.probe(key1) == nullptr);
    assert(table.probe(collisionKey) == nullptr);


    // --------------------------------------------------------
    // Test 10: Positive mate score retrieved at a different ply
    // --------------------------------------------------------

    constexpr int positiveMateAtStore = 29'990;
    constexpr int storePly = 5;
    constexpr int retrievePly = 9;

    const int positiveStored =
        scoreToTT(positiveMateAtStore, storePly);

    assert(positiveStored == 29'995);

    // Retrieving four plies deeper must reduce the positive
    // mate score by four, preserving the same absolute mate distance.
    assert(
        scoreFromTT(positiveStored, retrievePly)
        == 29'986
    );


    // --------------------------------------------------------
    // Test 11: Negative mate score retrieved at a different ply
    // --------------------------------------------------------

    constexpr int negativeMateAtStore = -29'990;

    const int negativeStored =
        scoreToTT(negativeMateAtStore, storePly);

    assert(negativeStored == -29'995);

    // A losing mate score becomes four points less negative
    // when retrieved four plies deeper.
    assert(
        scoreFromTT(negativeStored, retrievePly)
        == -29'986
    );


    // --------------------------------------------------------
    // Test 12: Mate threshold boundary
    // --------------------------------------------------------

    // TT_MATE_THRESHOLD is 30,000 - 128 = 29,872.
    // Scores immediately below the threshold are evaluations,
    // not mate scores, and must remain unchanged.
    constexpr int belowPositiveThreshold = 29'871;
    constexpr int atPositiveThreshold = 29'872;

    constexpr int belowNegativeThreshold = -29'871;
    constexpr int atNegativeThreshold = -29'872;

    assert(
        scoreToTT(belowPositiveThreshold, storePly)
        == belowPositiveThreshold
    );

    assert(
        scoreToTT(belowNegativeThreshold, storePly)
        == belowNegativeThreshold
    );

    assert(
        scoreToTT(atPositiveThreshold, storePly)
        == atPositiveThreshold + storePly
    );

    assert(
        scoreToTT(atNegativeThreshold, storePly)
        == atNegativeThreshold - storePly
    );


    // --------------------------------------------------------
    // Test 13: Ordinary scores near the mate threshold
    // --------------------------------------------------------

    constexpr int ordinaryPositiveScore = 29'871;
    constexpr int ordinaryNegativeScore = -29'871;

    const int ordinaryPositiveStored =
        scoreToTT(ordinaryPositiveScore, storePly);

    const int ordinaryNegativeStored =
        scoreToTT(ordinaryNegativeScore, storePly);

    assert(ordinaryPositiveStored == ordinaryPositiveScore);
    assert(ordinaryNegativeStored == ordinaryNegativeScore);

    assert(
        scoreFromTT(ordinaryPositiveStored, retrievePly)
        == ordinaryPositiveScore
    );

    assert(
        scoreFromTT(ordinaryNegativeStored, retrievePly)
        == ordinaryNegativeScore
    );


    // --------------------------------------------------------
    // Test 14: Actual TT entry preserves mate distance across plies
    // --------------------------------------------------------

    table.clear();

    constexpr std::uint64_t mateKey = 987654321ULL;

    table.store(
        mateKey,
        10,
        positiveMateAtStore,
        BoundType::EXACT,
        std::nullopt,
        12,
        storePly
    );

    entry = table.probe(mateKey);

    assert(entry != nullptr);
    assert(entry->score == positiveStored);

    assert(
        scoreFromTT(entry->score, retrievePly)
        == 29'986
    );

    table.clear();

    table.store(
        mateKey,
        10,
        negativeMateAtStore,
        BoundType::EXACT,
        std::nullopt,
        12,
        storePly
    );

    entry = table.probe(mateKey);

    assert(entry != nullptr);
    assert(entry->score == negativeStored);

    assert(
        scoreFromTT(entry->score, retrievePly)
        == -29'986
    );


  
        // --------------------------------------------------------
    // Test 15: Positive mate score at maximum supported ply
    // --------------------------------------------------------

    constexpr int maxSupportedPly = 127;
    constexpr int positiveMateAtMaxPly = 29'872;

    const int positiveMaxStored =
        scoreToTT(positiveMateAtMaxPly, maxSupportedPly);

    assert(positiveMaxStored == 29'999);

    assert(
        scoreFromTT(positiveMaxStored, maxSupportedPly)
        == positiveMateAtMaxPly
    );

    assert(
        scoreFromTT(positiveMaxStored, 0)
        == 29'999
    );


    // --------------------------------------------------------
    // Test 16: Negative mate score at maximum supported ply
    // --------------------------------------------------------

    constexpr int negativeMateAtMaxPly = -29'872;

    const int negativeMaxStored =
        scoreToTT(negativeMateAtMaxPly, maxSupportedPly);

    assert(negativeMaxStored == -29'999);

    assert(
        scoreFromTT(negativeMaxStored, maxSupportedPly)
        == negativeMateAtMaxPly
    );

    assert(
        scoreFromTT(negativeMaxStored, 0)
        == -29'999
    );


    // --------------------------------------------------------
    // Test 17: Threshold boundary at maximum supported ply
    // --------------------------------------------------------

    constexpr int belowThreshold = 29'871;

    assert(
        scoreToTT(belowThreshold, maxSupportedPly)
        == belowThreshold
    );

    assert(
        scoreToTT(-belowThreshold, maxSupportedPly)
        == -belowThreshold
    );


    // --------------------------------------------------------
    // Test 18: Maximum-ply mate normalization through TT entry
    // --------------------------------------------------------

    table.clear();

    constexpr std::uint64_t maxPlyMateKey = 987654322ULL;

    table.store(
        maxPlyMateKey,
        10,
        positiveMateAtMaxPly,
        BoundType::EXACT,
        std::nullopt,
        0,
        maxSupportedPly
    );

    entry = table.probe(maxPlyMateKey);

    assert(entry != nullptr);
    assert(entry->score == 29'999);

    assert(
        scoreFromTT(entry->score, 0)
        == 29'999
    );

    table.clear();

    table.store(
        maxPlyMateKey,
        10,
        negativeMateAtMaxPly,
        BoundType::EXACT,
        std::nullopt,
        0,
        maxSupportedPly
    );

    entry = table.probe(maxPlyMateKey);

    assert(entry != nullptr);
    assert(entry->score == -29'999);

    assert(
        scoreFromTT(entry->score, 0)
        == -29'999
    );
      std::cout
        << "All transposition table tests passed.\n";

    return 0;
}
