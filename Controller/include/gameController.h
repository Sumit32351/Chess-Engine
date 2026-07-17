#include "bitboard.h"
#include "engine.h"
#include "userInterface.h"
#include <iostream>

class gameController{
private:

    // Centralized board manager
    BitBoard B;
    UserInterface U;
    Engine E;
    GAME_STATUS status = RUNNING;

    const Color bot;

    // selected piece related data
    Square fromSquare = NO_SQUARE;
    MoveList validMoves; // an array showing possible valid moves by the selected piece
                         //  (can  be empty if no validmoves / no piece selected)

    // pending promotion-piece selection
    bool awaitingPromotion = false;
    Square promotionSquare = NO_SQUARE;   // destination square of the pending promotion
    MoveList promotionMoves;              // the candidate flagged moves for that destination

    PieceType promotionChoiceForClick(Square clicked) const;

    void print_previous_move();
    
public:
    gameController(Color botColour) : bot(botColour){
        B.init();
    }

    void run();

    bool userActionIsValid();

    // false if move was selecting a piece, true if move a piece
    void manifestUserAction();

    // resolves the second click of a promotion (piece choice or cancel)
    void resolvePromotionSelection();

    void updateGameStatus();

    
};
