
#pragma once

#include "board.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace knightfall {

// Castling-right bit flags.
constexpr std::uint8_t WHITE_KING_SIDE  = 1;
constexpr std::uint8_t WHITE_QUEEN_SIDE = 2;
constexpr std::uint8_t BLACK_KING_SIDE  = 4;
constexpr std::uint8_t BLACK_QUEEN_SIDE = 8;

constexpr std::uint8_t ALL_CASTLING_RIGHTS = 15;


// Result returned by Position::validate().
struct ValidationResult {

    std::vector<std::string> errors;

    bool isValid() const {
        return errors.empty();
    }

    void addError(const std::string& error) {
        errors.push_back(error);
    }
};


struct Position {

    Board board{};

    // Incremental Zobrist hash of the current position.
    std::uint64_t zobristHash = 0;

    Color sideToMove = Color::WHITE;

    std::uint8_t castlingRights = ALL_CASTLING_RIGHTS;

    // Square index 0-63, or -1 if unavailable.
    int enPassantSquare = -1;

    int halfmoveClock = 0;

    int fullmoveNumber = 1;

    void setStartingPosition();

    bool hasCastlingRight(std::uint8_t right) const;

    void clearCastlingRight(std::uint8_t right);

    void setEnPassantSquare(int square);

    void clearEnPassantSquare();

    // Checks position consistency without modifying the position.
    ValidationResult validate() const;
};

}

