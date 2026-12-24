
#include "core/transposition_table.hpp"

#include <algorithm>
#include <limits>

namespace knightfall {

namespace {

constexpr int TT_MATE_SCORE = 30'000;
constexpr int TT_MAX_PLY = 128;
constexpr int TT_MATE_THRESHOLD =
    TT_MATE_SCORE - TT_MAX_PLY;

} // namespace


TranspositionTable::TranspositionTable(
    std::size_t megabytes
) {

    constexpr std::size_t BYTES_PER_MEGABYTE =
        1024 * 1024;

    const std::size_t requestedBytes =
        megabytes > 0
            ? megabytes * BYTES_PER_MEGABYTE
            : BYTES_PER_MEGABYTE;

    const std::size_t entryCount =
        std::max<std::size_t>(
            1,
            requestedBytes / sizeof(TTEntry)
        );

    entries.resize(entryCount);
}


void TranspositionTable::clear() {

    for (TTEntry& entry : entries) {
        entry = TTEntry{};
    }
}


std::size_t TranspositionTable::indexFor(
    std::uint64_t key
) const {

    return static_cast<std::size_t>(
        key % entries.size()
    );
}


const TTEntry* TranspositionTable::probe(
    std::uint64_t key
) const {

    const TTEntry& entry = entries[indexFor(key)];

    if (!entry.valid || entry.key != key) {
        return nullptr;
    }

    return &entry;
}


void TranspositionTable::store(
    std::uint64_t key,
    int depth,
    int score,
    BoundType bound,
    const std::optional<Move>& bestMove,
    int halfmoveClock,
    int ply
) {

    TTEntry& entry = entries[indexFor(key)];

    const bool samePosition =
        entry.valid && entry.key == key;

    // Preserve deeper information when a shallower search
    // reaches a different position at the same table index.
    if (entry.valid &&
        !samePosition &&
        depth < entry.depth) {
        return;
    }

    // Do not replace a deeper result for the same position
    // with a shallower non-exact result.
    if (samePosition &&
        depth < entry.depth &&
        bound != BoundType::EXACT) {
        return;
    }

    std::optional<Move> moveToStore = bestMove;

    // Preserve an existing move if the new search did not
    // produce one.
    if (!moveToStore && samePosition) {
        moveToStore = entry.bestMove;
    }

    entry.key = key;
    entry.bestMove = moveToStore;
    entry.score = scoreToTT(score, ply);
    entry.depth = depth;
    entry.halfmoveClock = halfmoveClock;
    entry.bound = bound;
    entry.valid = true;
}


std::size_t TranspositionTable::capacity() const {
    return entries.size();
}


int scoreToTT(int score, int ply) {

    if (score >= TT_MATE_THRESHOLD) {
        return score + ply;
    }

    if (score <= -TT_MATE_THRESHOLD) {
        return score - ply;
    }

    return score;
}


int scoreFromTT(int score, int ply) {

    if (score >= TT_MATE_THRESHOLD) {
        return score - ply;
    }

    if (score <= -TT_MATE_THRESHOLD) {
        return score + ply;
    }

    return score;
}

} // namespace knightfall
