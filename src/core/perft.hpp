
#pragma once

#include "position.hpp"

#include <cstdint>
#include <iosfwd>

namespace knightfall {

std::uint64_t perft(Position& position, int depth);

std::uint64_t perftDivide(Position& position, int depth, std::ostream& output);

}

