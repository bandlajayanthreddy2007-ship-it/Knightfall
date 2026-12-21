#include "core/board.hpp"

#include <sstream>

namespace knightfall {
    void Board::clear() {

    pieces.fill(EMPTY_BB);

    whiteOccupancy = EMPTY_BB;
    blackOccupancy = EMPTY_BB;
    allOccupancy = EMPTY_BB;
}
void Board::setStartingPosition() {

    clear();

    // White pieces

    pieces[0] = rankMask(1);

    pieces[1] =
        squareBB(1) | squareBB(6);

    pieces[2] =
        squareBB(2) | squareBB(5);

    pieces[3] =
        squareBB(0) | squareBB(7);

    pieces[4] = squareBB(3);
    pieces[5] = squareBB(4);

    // Black pieces

    pieces[6] = rankMask(6);

    pieces[7] =
        squareBB(57) | squareBB(62);

    pieces[8] =
        squareBB(58) | squareBB(61);

    pieces[9] =
        squareBB(56) | squareBB(63);

    pieces[10] = squareBB(59);
    pieces[11] = squareBB(60);

    updateOccupancy();
}
void Board::updateOccupancy() {

    whiteOccupancy = EMPTY_BB;
    blackOccupancy = EMPTY_BB;

    for (int i = 0; i < 6; ++i) {

        whiteOccupancy |= pieces[i];

        blackOccupancy |= pieces[i + 6];
    }

    allOccupancy = whiteOccupancy | blackOccupancy;
}
std::string Board::toString() const {

    constexpr char symbols[] = {
        '.', 'P', 'N', 'B', 'R', 'Q', 'K',
        'p', 'n', 'b', 'r', 'q', 'k'
    };

    std::ostringstream output;

    for (int rank = 7; rank >= 0; --rank) {

        output << rank + 1 << " ";

        for (int file = 0; file < 8; ++file) {

            const int square = rank * 8 + file;

            char symbol = '.';

            for (int piece = 0; piece < 12; ++piece) {

                if (getBit(pieces[piece], square)) {

                    symbol = symbols[piece + 1];

                    break;
                }
            }

            output << symbol << " ";
        }

        output << '\n';
    }

    output << "  a b c d e f g h\n";

    return output.str();
}

}