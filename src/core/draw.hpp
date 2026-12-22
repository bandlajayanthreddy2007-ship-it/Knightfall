
#pragma once

#include "position.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace knightfall {

class RepetitionHistory {
public:
    void push(std::uint64_t hash);
    void pop();

    std::size_t currentPositionOccurrences() const;

    bool isThreefoldRepetition() const;

    std::size_t size() const;
    void clear();

private:
    std::vector<std::uint64_t> hashes;
};

// Move-count draw rules
bool isFiftyMoveRuleDraw(const Position& position);

bool isSeventyFiveMoveRuleDraw(const Position& position);

// Repetition draw
bool isThreefoldRepetitionDraw(const RepetitionHistory& history);

// Stalemate
bool isStalemate(const Position& position);

// Insufficient material / dead position
bool isInsufficientMaterial(const Position& position);

}

