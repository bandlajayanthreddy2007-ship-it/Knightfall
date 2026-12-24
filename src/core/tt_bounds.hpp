#pragma once

#include "core/transposition_table.hpp"

namespace knightfall::detail {

inline bool canCutoffWithTTBound(
    BoundType bound,
    int ttScore,
    int alpha,
    int beta
) {
    switch (bound) {
        case BoundType::EXACT:
            return true;

        case BoundType::LOWERBOUND:
            return ttScore >= beta;

        case BoundType::UPPERBOUND:
            return ttScore <= alpha;
    }

    return false;
}

} // namespace knightfall::detail
