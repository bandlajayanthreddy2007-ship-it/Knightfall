
#include "core/fen.hpp"
#include "core/bitboard.hpp"
#include "core/zobrist.hpp"

#include <array>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

namespace knightfall {

namespace {

Piece charToPiece(char c) {
    switch (c) {
        case 'P': return Piece::W_PAWN;
        case 'N': return Piece::W_KNIGHT;
        case 'B': return Piece::W_BISHOP;
        case 'R': return Piece::W_ROOK;
        case 'Q': return Piece::W_QUEEN;
        case 'K': return Piece::W_KING;

        case 'p': return Piece::B_PAWN;
        case 'n': return Piece::B_KNIGHT;
        case 'b': return Piece::B_BISHOP;
        case 'r': return Piece::B_ROOK;
        case 'q': return Piece::B_QUEEN;
        case 'k': return Piece::B_KING;

        default: return Piece::NONE;
    }
}

char pieceToChar(Piece piece) {
    switch (piece) {
        case Piece::W_PAWN:   return 'P';
        case Piece::W_KNIGHT: return 'N';
        case Piece::W_BISHOP: return 'B';
        case Piece::W_ROOK:   return 'R';
        case Piece::W_QUEEN:  return 'Q';
        case Piece::W_KING:   return 'K';

        case Piece::B_PAWN:   return 'p';
        case Piece::B_KNIGHT: return 'n';
        case Piece::B_BISHOP: return 'b';
        case Piece::B_ROOK:   return 'r';
        case Piece::B_QUEEN:  return 'q';
        case Piece::B_KING:   return 'k';

        default: return '?';
    }
}

int squareFromName(const std::string& name) {
    if (name.size() != 2) {
        return -1;
    }

    const char file = name[0];
    const char rank = name[1];

    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        return -1;
    }

    return (rank - '1') * 8 + (file - 'a');
}

std::string squareToName(int square) {
    if (square < 0 || square >= 64) {
        return "-";
    }

    std::string name = "a1";
    name[0] = static_cast<char>('a' + square % 8);
    name[1] = static_cast<char>('1' + square / 8);
    return name;
}

bool parseNonNegativeInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    int result = 0;

    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }

        const int digit = c - '0';

        if (result > (2147483647 - digit) / 10) {
            return false;
        }

        result = result * 10 + digit;
    }

    value = result;
    return true;
}

} // anonymous namespace


bool parseFEN(const std::string& fen, Position& position) {
    std::istringstream input(fen);

    std::string placement;
    std::string activeColor;
    std::string castling;
    std::string enPassant;
    std::string halfmove;
    std::string fullmove;
    std::string extra;

    if (!(input >> placement >> activeColor >> castling
                >> enPassant >> halfmove >> fullmove)) {
        return false;
    }

    // A FEN string must contain exactly six fields.
    if (input >> extra) {
        return false;
    }

    if (activeColor != "w" && activeColor != "b") {
        return false;
    }

    Position parsed;
    parsed.board.clear();

    // --------------------------------------------------------
    // 1. Parse piece placement
    // --------------------------------------------------------

    int rank = 7;
    int file = 0;

    for (char c : placement) {
        if (c == '/') {
            if (file != 8 || rank == 0) {
                return false;
            }

            --rank;
            file = 0;
            continue;
        }

        if (c >= '1' && c <= '8') {
            file += c - '0';

            if (file > 8) {
                return false;
            }

            continue;
        }

        const Piece piece = charToPiece(c);

        if (piece == Piece::NONE || file >= 8) {
            return false;
        }

        const int square = rank * 8 + file;
        setBit(parsed.board.pieces[pieceIndex(piece)], square);
        ++file;
    }

    if (rank != 0 || file != 8) {
        return false;
    }

    // --------------------------------------------------------
    // 2. Parse active color
    // --------------------------------------------------------

    parsed.sideToMove =
        (activeColor == "w") ? Color::WHITE : Color::BLACK;

    // --------------------------------------------------------
    // 3. Parse castling rights
    // --------------------------------------------------------

    parsed.castlingRights = 0;

    if (castling != "-") {
        for (char c : castling) {
            std::uint8_t right = 0;

            switch (c) {
                case 'K': right = WHITE_KING_SIDE; break;
                case 'Q': right = WHITE_QUEEN_SIDE; break;
                case 'k': right = BLACK_KING_SIDE; break;
                case 'q': right = BLACK_QUEEN_SIDE; break;
                default: return false;
            }

            if ((parsed.castlingRights & right) != 0) {
                return false;
            }

            parsed.castlingRights |= right;
        }
    }

    // --------------------------------------------------------
    // 4. Parse en passant target square
    // --------------------------------------------------------

    parsed.enPassantSquare = -1;

    if (enPassant != "-") {
        const int square = squareFromName(enPassant);

        if (square == -1) {
            return false;
        }

        const int expectedRank =
            (parsed.sideToMove == Color::WHITE) ? 5 : 2;

        if (rankOf(static_cast<Square>(square)) != expectedRank) {
            return false;
        }

        parsed.enPassantSquare = square;
    }

    // --------------------------------------------------------
    // 5. Parse halfmove clock and fullmove number
    // --------------------------------------------------------

    if (!parseNonNegativeInt(halfmove, parsed.halfmoveClock)) {
        return false;
    }

    if (!parseNonNegativeInt(fullmove, parsed.fullmoveNumber) ||
        parsed.fullmoveNumber < 1) {
        return false;
    }

    // --------------------------------------------------------
    // 6. Update occupancy bitboards
    // --------------------------------------------------------

    parsed.board.updateOccupancy();

    // --------------------------------------------------------
    // 7. Initialize Zobrist hash
    // --------------------------------------------------------

    parsed.zobristHash = computeZobristHash(parsed);

    // Only modify the caller's position after successful parsing.
    position = parsed;

    return true;
}


// ============================================================
// Convert Position into FEN
// ============================================================

std::string toFEN(const Position& position) {
    std::ostringstream output;

    // --------------------------------------------------------
    // 1. Piece placement
    // --------------------------------------------------------

    for (int rank = 7; rank >= 0; --rank) {
        int emptySquares = 0;

        for (int file = 0; file < 8; ++file) {
            const int square = rank * 8 + file;
            Piece foundPiece = Piece::NONE;

            for (int i = 0; i < 12; ++i) {
                if (getBit(position.board.pieces[i], square)) {
                    foundPiece = static_cast<Piece>(i + 1);
                    break;
                }
            }

            if (foundPiece == Piece::NONE) {
                ++emptySquares;
            } else {
                if (emptySquares > 0) {
                    output << emptySquares;
                    emptySquares = 0;
                }

                output << pieceToChar(foundPiece);
            }
        }

        if (emptySquares > 0) {
            output << emptySquares;
        }

        if (rank > 0) {
            output << '/';
        }
    }

    // --------------------------------------------------------
    // 2. Active color
    // --------------------------------------------------------

    output << ' '
           << (position.sideToMove == Color::WHITE ? 'w' : 'b');

    // --------------------------------------------------------
    // 3. Castling rights
    // --------------------------------------------------------

    output << ' ';

    bool hasCastlingRights = false;

    if (position.hasCastlingRight(WHITE_KING_SIDE)) {
        output << 'K';
        hasCastlingRights = true;
    }

    if (position.hasCastlingRight(WHITE_QUEEN_SIDE)) {
        output << 'Q';
        hasCastlingRights = true;
    }

    if (position.hasCastlingRight(BLACK_KING_SIDE)) {
        output << 'k';
        hasCastlingRights = true;
    }

    if (position.hasCastlingRight(BLACK_QUEEN_SIDE)) {
        output << 'q';
        hasCastlingRights = true;
    }

    if (!hasCastlingRights) {
        output << '-';
    }

    // --------------------------------------------------------
    // 4. En passant target square
    // --------------------------------------------------------

    output << ' ' << squareToName(position.enPassantSquare);

    // --------------------------------------------------------
    // 5 and 6. Move counters
    // --------------------------------------------------------

    output << ' '
           << position.halfmoveClock
           << ' '
           << position.fullmoveNumber;

    return output.str();
}

} // namespace knightfall
