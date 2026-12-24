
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
    // Test 4: Mate score normalization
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


    std::cout
        << "All transposition table tests passed.\n";

    return 0;
}
