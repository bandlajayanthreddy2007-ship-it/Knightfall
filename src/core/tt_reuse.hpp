#pragma once

namespace knightfall::detail {

inline bool canReuseTTScore(
    bool atReversibleBoundary,
    bool claimAvailable,
    int storedHalfmoveClock,
    int currentHalfmoveClock,
    int storedDepth,
    int requestedDepth
) {
    return atReversibleBoundary &&
           !claimAvailable &&
           storedHalfmoveClock == currentHalfmoveClock &&
           storedDepth >= requestedDepth;
}

} // namespace knightfall::detail
