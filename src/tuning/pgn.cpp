#include "tuning/pgn.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace knightfall::tuning {

namespace {

bool isWhitespace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

std::string trim(const std::string& value) {
    std::size_t first = 0;

    while (first < value.size() && isWhitespace(value[first])) {
        ++first;
    }

    std::size_t last = value.size();

    while (last > first && isWhitespace(value[last - 1])) {
        --last;
    }

    return value.substr(first, last - first);
}

bool isResultToken(const std::string& token) {
    return token == "1-0" ||
           token == "0-1" ||
           token == "1/2-1/2" ||
           token == "*";
}

std::string removeMoveNumberPrefix(const std::string& token) {
    std::size_t index = 0;

    while (index < token.size() &&
           std::isdigit(static_cast<unsigned char>(token[index]))) {
        ++index;
    }

    if (index == 0 || index >= token.size() ||
        token[index] != '.') {
        return token;
    }

    while (index < token.size() && token[index] == '.') {
        ++index;
    }

    return token.substr(index);
}

std::string removeAnnotationSuffix(std::string token) {
    while (!token.empty() &&
           (token.back() == '!' || token.back() == '?')) {
        token.pop_back();
    }

    return token;
}

bool parseHeader(
    const std::string& line,
    std::string& key,
    std::string& value
) {
    const std::string content = trim(line);

    if (content.size() < 4 ||
        content.front() != '[' ||
        content.back() != ']') {
        return false;
    }

    std::size_t index = 1;

    while (index < content.size() - 1 &&
           isWhitespace(content[index])) {
        ++index;
    }

    const std::size_t keyStart = index;

    while (index < content.size() - 1 &&
           !isWhitespace(content[index])) {
        ++index;
    }

    if (index == keyStart) {
        return false;
    }

    key = content.substr(keyStart, index - keyStart);

    while (index < content.size() - 1 &&
           isWhitespace(content[index])) {
        ++index;
    }

    if (index >= content.size() - 1 ||
        content[index] != '"') {
        return false;
    }

    ++index;

    std::string parsedValue;
    bool closedQuote = false;

    while (index < content.size() - 1) {
        const char c = content[index++];

        if (c == '\\' && index < content.size() - 1) {
            parsedValue.push_back(content[index++]);
        } else if (c == '"') {
            closedQuote = true;
            break;
        } else {
            parsedValue.push_back(c);
        }
    }

    if (!closedQuote) {
        return false;
    }

    while (index < content.size() - 1 &&
           isWhitespace(content[index])) {
        ++index;
    }

    if (index != content.size() - 1) {
        return false;
    }

    value = std::move(parsedValue);
    return true;
}

void finishGame(
    PGNGame& game,
    bool& hasGame,
    PGNParseResult& result
) {
    if (!hasGame) {
        return;
    }

    const auto headerResult = game.headers.find("Result");

    if (headerResult != game.headers.end() &&
        headerResult->second != game.result &&
        game.result != "*") {
        result.errors.push_back(
            "PGN header result does not match movetext result."
        );
    }

    result.games.push_back(std::move(game));

    game = PGNGame{};
    hasGame = false;
}

} // namespace

PGNParseResult parsePGN(const std::string& input) {
    PGNParseResult result;

    PGNGame currentGame;

    bool hasGame = false;
    bool inHeaderSection = true;
    bool inBraceComment = false;

    int variationDepth = 0;

    std::string token;

    auto processToken = [&]() {
        if (token.empty()) {
            return;
        }

        std::string value = removeMoveNumberPrefix(token);
        token.clear();

        if (value.empty()) {
            return;
        }

        if (isResultToken(value)) {
            currentGame.result = value;
            hasGame = true;

            finishGame(currentGame, hasGame, result);
            inHeaderSection = true;
            return;
        }

        if (value.front() == '$') {
            return;
        }

        value = removeAnnotationSuffix(std::move(value));

        if (value.empty()) {
            return;
        }

        currentGame.moves.push_back(std::move(value));
        hasGame = true;
    };

    std::istringstream lines(input);
    std::string line;

    while (std::getline(lines, line)) {
        const std::string cleaned = trim(line);

        // Detect the beginning of a new PGN header section.
        if (!cleaned.empty() && cleaned.front() == '[') {
            if (!inHeaderSection) {
                processToken();
                finishGame(currentGame, hasGame, result);
                inHeaderSection = true;
            }

            std::string key;
            std::string value;

            if (!parseHeader(cleaned, key, value)) {
                result.errors.push_back(
                    "Malformed PGN header: " + cleaned
                );
                continue;
            }

            currentGame.headers[key] = value;
            hasGame = true;
            continue;
        }

        if (!cleaned.empty()) {
            inHeaderSection = false;
        }

        bool inSemicolonComment = false;

        for (char c : line) {
            if (inSemicolonComment) {
                continue;
            }

            if (inBraceComment) {
                if (c == '}') {
                    inBraceComment = false;
                }
                continue;
            }

            if (variationDepth > 0) {
                if (c == '(') {
                    ++variationDepth;
                } else if (c == ')') {
                    --variationDepth;
                } else if (c == '{') {
                    inBraceComment = true;
                } else if (c == ';') {
                    inSemicolonComment = true;
                }
                continue;
            }

            if (c == '{') {
                processToken();
                inBraceComment = true;
            } else if (c == ';') {
                processToken();
                inSemicolonComment = true;
            } else if (c == '(') {
                processToken();
                variationDepth = 1;
            } else if (c == ')') {
                result.errors.push_back(
                    "Unexpected closing variation parenthesis."
                );
            } else if (isWhitespace(c)) {
                processToken();
            } else {
                token.push_back(c);
            }
        }
    }

    processToken();

    if (inBraceComment) {
        result.errors.push_back(
            "Unterminated PGN brace comment."
        );
    }

    if (variationDepth != 0) {
        result.errors.push_back(
            "Unterminated PGN variation."
        );
    }

    finishGame(currentGame, hasGame, result);

    return result;
}

PGNParseResult parsePGNFile(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        PGNParseResult result;

        result.errors.push_back(
            "Unable to open PGN file: " + path
        );

        return result;
    }

    std::ostringstream contents;
    contents << file.rdbuf();

    return parsePGN(contents.str());
}

} // namespace knightfall::tuning