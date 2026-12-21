
#pragma once

#include "position.hpp"

#include <cstdint>

namespace knightfall {

std::uint64_t perft(Position& position, int depth);

}
