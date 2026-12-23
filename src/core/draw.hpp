
#pragma once

#include "position.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace knightfall {

class RepetitionHistory {

public:

    // Add a position hash to the history.
    // irreversible = true starts a new repetition segment.
    void push(
        std::uint64_t hash,
        bool irreversible = false
    );

    // Remove the latest position and restore
    // the previous repetition boundary.
    void pop();

    // Number of occurrences of the current position
    // within the current reversible segment.
    std::size_t currentPositionOccurrences() const;

    bool isThreefoldRepetition() const;

    std::size_t size() const;

    // Check whether the latest recorded hash matches
    // the supplied position hash.
    bool endsWith(std::uint64_t hash) const;

    void clear();

private:

    // Position hashes in chronological order.
    std::vector<std::uint64_t> hashes;

    // Starting index of the reversible segment
    // associated with each corresponding hash.
    std::vector<std::size_t> reversibleStartIndices;
};


// ============================================================
// MOVE-COUNT DRAW RULES
// ============================================================

bool isFiftyMoveRuleDraw(const Position& position);

bool isSeventyFiveMoveRuleDraw(const Position& position);


// ============================================================
// REPETITION DRAW
// ============================================================

bool isThreefoldRepetitionDraw(
    const RepetitionHistory& history
);


// ============================================================
// STALEMATE
// ============================================================

bool isStalemate(const Position& position);


// ============================================================
// INSUFFICIENT MATERIAL / DEAD POSITION
// ============================================================

bool isInsufficientMaterial(const Position& position);

} // namespace knightfall

