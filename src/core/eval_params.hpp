
#pragma once

namespace knightfall {

struct EvalParams {

    // Material values
    int pawnValue = 100;
    int knightValue = 300;
    int bishopValue = 320;
    int rookValue = 500;
    int queenValue = 900;

    // Pawn structure
    int doubledPawnPenalty = 15;
    int isolatedPawnPenalty = 15;

    // Bishop evaluation
    int bishopPairBonus = 30;
    int badBishopPenalty = 10;

    // Rook evaluation
    int openFileBonus = 20;
    int semiOpenFileBonus = 10;
    int rookSeventhRankBonus = 15;

    // Mobility
    int knightMobilityWeight = 4;
    int bishopMobilityWeight = 3;
    int rookMobilityWeight = 2;
    int queenMobilityWeight = 1;

    // Knight outposts
    int knightOutpostBonus = 20;

    // King safety
    int pawnShieldBonus = 12;
    int openKingFilePenalty = 18;
    int semiOpenKingFilePenalty = 10;
    int kingSidePlacementBonus = 12;

    int pawnKingPressureWeight = 2;
    int knightKingPressureWeight = 4;
    int bishopKingPressureWeight = 3;
    int rookKingPressureWeight = 4;
    int queenKingPressureWeight = 5;
    int kingKingPressureWeight = 2;
    // Piece placement
    int pawnAdvancementWeight = 5;
    int pawnCentralFileBonus = 10;
    int knightCentralizationWeight = 4;
    int bishopCentralizationWeight = 2;
    int rookAdvancementWeight = 2;
    int queenCentralizationWeight = 1;

    // Passed pawns
    int passedPawnRankBonus = 10;
    
};

} // namespace knightfall
