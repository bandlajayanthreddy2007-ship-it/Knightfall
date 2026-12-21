#pragma once

#include "position.hpp"
#include <string>

namespace knightfall {

bool parseFEN(const std::string& fen, Position& position);

std::string toFEN(const Position& position);

}