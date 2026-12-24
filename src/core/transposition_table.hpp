
#pragma once

#include "move.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace knightfall {

enum class BoundType : std::uint8_t {
    EXACT,
    LOWERBOUND,
    UPPERBOUND
};

struct TTEntry {
    std::uint64_t key = 0;
    std::optional<Move> bestMove;

    int score = 0;
    int depth = -1;
    int halfmoveClock = 0;

    BoundType bound = BoundType::EXACT;
    bool valid = false;
};

class TranspositionTable {

public:

    explicit TranspositionTable(
        std::size_t megabytes = 16
    );

    // Remove all stored entries.
    void clear();

    // Returns an entry only when its full Zobrist key matches.
    const TTEntry* probe(std::uint64_t key) const;

    // Store a search result, applying depth-preferred replacement.
    void store(
        std::uint64_t key,
        int depth,
        int score,
        BoundType bound,
        const std::optional<Move>& bestMove,
        int halfmoveClock,
        int ply
    );

    std::size_t capacity() const;

private:

    std::vector<TTEntry> entries;

    std::size_t indexFor(std::uint64_t key) const;
};

// Convert mate scores when storing and retrieving TT entries.
// This keeps mate distance correct when the same position is
// encountered at a different search ply.
int scoreToTT(int score, int ply);
int scoreFromTT(int score, int ply);

} // namespace knightfall
