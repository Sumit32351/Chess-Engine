#include "bitboard.h"
#include "engine.h"
#include "userInterface.h"

class gameController{
private:

    // Centralized board manager
    BitBoard B;
    UserInterface U;
    Engine E;
    GAME_STATUS status = RUNNING;

    const Color bot;

    // selected piece related data
    uint8_t fromSquare = -1; 
    MoveList validMoves; // an array showing possible valid moves by the selected piece
                         //  (can  be empty if no validmoves / no piece selected)


public: 
    gameController(Color botColour) : bot(botColour){
        B.init();
    }

    void run();

    bool userActionIsValid();

    // false if move was selecting a piece, true if move a piece
    void manifestUserAction();

    void updateGameStatus();

};
