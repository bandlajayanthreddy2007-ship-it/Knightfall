#include "tuning/san.hpp"

#include "core/bitboard.hpp"
#include "core/movegen.hpp"

#include <cctype>
#include <string>
#include <vector>

namespace knightfall::tuning {

namespace {

struct ParsedSAN {
    PieceType pieceType = PieceType::PAWN;

    int destinationFile = -1;
    int destinationRank = -1;

    int originFile = -1;
    int originRank = -1;

    bool isCapture = false;
    bool isPromotion = false;
    PieceType promotion = PieceType::QUEEN;

    bool kingSideCastle = false;
    bool queenSideCastle = false;
};

Piece pieceAt(const Position& position, Square square) {
    const int index = squareIndex(square);

    for (int i = 0; i < 12; ++i) {
        if (getBit(position.board.pieces[i], index)) {
            return static_cast<Piece>(i + 1);
        }
    }

    return Piece::NONE;
}

bool isFile(char c) {
    return c >= 'a' && c <= 'h';
}

bool isRank(char c) {
    return c >= '1' && c <= '8';
}

int fileIndex(char c) {
    return static_cast<int>(c - 'a');
}

int rankIndex(char c) {
    return static_cast<int>(c - '1');
}

bool parsePieceType(char c, PieceType& type) {
    switch (c) {
        case 'K': type = PieceType::KING; return true;
        case 'Q': type = PieceType::QUEEN; return true;
        case 'R': type = PieceType::ROOK; return true;
        case 'B': type = PieceType::BISHOP; return true;
        case 'N': type = PieceType::KNIGHT; return true;
        default: return false;
    }
}

bool parsePromotion(char c, PieceType& type) {
    switch (c) {
        case 'Q': type = PieceType::QUEEN; return true;
        case 'R': type = PieceType::ROOK; return true;
        case 'B': type = PieceType::BISHOP; return true;
        case 'N': type = PieceType::KNIGHT; return true;
        default: return false;
    }
}

std::string normalizeSAN(std::string san) {
    // Remove trailing check and annotation suffixes.
    while (!san.empty()) {
        const char c = san.back();

        if (c == '+' || c == '#' ||
            c == '!' || c == '?') {
            san.pop_back();
        } else {
            break;
        }
    }

    // Accept zero-based castling notation as well.
    for (char& c : san) {
        if (c == '0') {
            c = 'O';
        }
    }

    return san;
}

bool parseSAN(
    const std::string& input,
    ParsedSAN& parsed,
    std::string& error
) {
    std::string san = normalizeSAN(input);

    if (san.empty()) {
        error = "Empty SAN token.";
        return false;
    }

    if (san == "O-O") {
        parsed.kingSideCastle = true;
        return true;
    }

    if (san == "O-O-O") {
        parsed.queenSideCastle = true;
        return true;
    }

    if (san.find('O') != std::string::npos) {
        error = "Invalid castling notation: " + input;
        return false;
    }

    // Parse promotion suffix, e.g. e8=Q or exd8=N.
    const std::size_t equals = san.find('=');

    if (equals != std::string::npos) {
        if (equals + 2 != san.size() ||
            !parsePromotion(san[equals + 1], parsed.promotion)) {
            error = "Invalid promotion notation: " + input;
            return false;
        }

        parsed.isPromotion = true;
        san.erase(equals);
    }

    if (san.size() < 2) {
        error = "SAN token is too short: " + input;
        return false;
    }

    // Destination square is always the final two characters.
    const std::size_t destination = san.size() - 2;

    const char destinationFile = san[destination];
    const char destinationRank = san[destination + 1];

    if (!isFile(destinationFile) || !isRank(destinationRank)) {
        error = "Invalid SAN destination square: " + input;
        return false;
    }

    parsed.destinationFile = fileIndex(destinationFile);
    parsed.destinationRank = rankIndex(destinationRank);

    san.erase(destination);

    // Identify the moving piece.
    if (!san.empty() && parsePieceType(san.front(), parsed.pieceType)) {
        san.erase(san.begin());
    }

    // Parse capture marker.
    const std::size_t capture = san.find('x');

    if (capture != std::string::npos) {
        if (san.find('x', capture + 1) != std::string::npos) {
            error = "Multiple capture markers in SAN: " + input;
            return false;
        }

        parsed.isCapture = true;
        san.erase(capture, 1);
    }

    // Remaining characters specify the origin file/rank.
    if (san.size() > 2) {
        error = "Invalid SAN disambiguation: " + input;
        return false;
    }

    for (char c : san) {
        if (isFile(c) && parsed.originFile == -1) {
            parsed.originFile = fileIndex(c);
        } else if (isRank(c) && parsed.originRank == -1) {
            parsed.originRank = rankIndex(c);
        } else {
            error = "Invalid SAN origin disambiguation: " + input;
            return false;
        }
    }

    if (parsed.pieceType == PieceType::PAWN &&
        parsed.isCapture &&
        parsed.originFile == -1) {
        error = "Pawn capture is missing its origin file: " + input;
        return false;
    }

    if (parsed.pieceType != PieceType::PAWN &&
        parsed.isPromotion) {
        error = "Only pawns can promote: " + input;
        return false;
    }

    return true;
}

bool matchesMove(
    const Position& position,
    const Move& move,
    const ParsedSAN& san
) {
    if (san.kingSideCastle) {
        return move.flag == MoveFlag::KING_CASTLE;
    }

    if (san.queenSideCastle) {
        return move.flag == MoveFlag::QUEEN_CASTLE;
    }

    const Piece movingPiece = pieceAt(position, move.from);

    if (movingPiece == Piece::NONE ||
        typeOf(movingPiece) != san.pieceType) {
        return false;
    }

    if (fileOf(move.to) != san.destinationFile ||
        rankOf(move.to) != san.destinationRank) {
        return false;
    }

    if (san.originFile != -1 &&
        fileOf(move.from) != san.originFile) {
        return false;
    }

    if (san.originRank != -1 &&
        rankOf(move.from) != san.originRank) {
        return false;
    }

    if (move.isCapture() != san.isCapture) {
        return false;
    }

    if (move.isPromotion() != san.isPromotion) {
        return false;
    }

    if (san.isPromotion && move.promotion != san.promotion) {
        return false;
    }

    return true;
}

} // namespace

bool resolveSAN(
    Position& position,
    const std::string& sanToken,
    Move& resolvedMove,
    std::string* error
) {
    if (error != nullptr) {
        error->clear();
    }

    ParsedSAN parsed;
    std::string parseError;

    if (!parseSAN(sanToken, parsed, parseError)) {
        if (error != nullptr) {
            *error = parseError;
        }
        return false;
    }

    std::vector<Move> legalMoves = generateLegalMoves(position);

    const Move* matchedMove = nullptr;
    int matchCount = 0;

    for (const Move& move : legalMoves) {
        if (!matchesMove(position, move, parsed)) {
            continue;
        }

        matchedMove = &move;
        ++matchCount;
    }

    if (matchCount == 0) {
        if (error != nullptr) {
            *error = "No legal move matches SAN token: " + sanToken;
        }
        return false;
    }

    if (matchCount > 1) {
        if (error != nullptr) {
            *error = "Ambiguous SAN token: " + sanToken;
        }
        return false;
    }

    resolvedMove = *matchedMove;
    return true;
}

} // namespace knightfall::tuning