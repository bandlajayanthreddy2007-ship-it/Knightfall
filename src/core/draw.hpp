
#pragma once

#include "position.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace knightfall {

class RepetitionHistory {

public:

    void push(
        std::uint64_t hash,
        bool irreversible = false
    );

    void pop();

    std::size_t currentPositionOccurrences() const;

    bool isThreefoldRepetition() const;

    std::size_t size() const;

    bool endsWith(std::uint64_t hash) const;

    // True when the current position is the first position
    // in its reversible segment.
    bool isAtReversibleBoundary() const;

    void clear();

private:

    std::vector<std::uint64_t> hashes;

    std::vector<std::size_t> reversibleStartIndices;
};

bool isFiftyMoveRuleDraw(const Position& position);

bool isSeventyFiveMoveRuleDraw(const Position& position);

bool isThreefoldRepetitionDraw(
    const RepetitionHistory& history
);

bool isStalemate(const Position& position);

bool isInsufficientMaterial(const Position& position);

} // namespace knightfall
