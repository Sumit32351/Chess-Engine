#include "gameController.h"

void gameController::run(){

    while(true){
        // manage the destructor for Game conrtoller(future necessary)
        if(U.shouldClose() || status != RUNNING)
            break;


        //continue the running game
        if(B.turn == bot){

            uint16_t move = E.getBestMove(B);
            U.draw(B, static_cast<Square>(fromSquare) , validMoves);
            updateGameStatus();
            

        }else{
            
            //listen if user did some action, reiterate if user did not do some action
            if(!U.listenToUserAction())
                continue;

            //resetListener for ui since we already entered decision loop
            U.resetListener();

            //Invalid actions have no effect on board state
            if(!userActionIsValid())
                continue;

            manifestUserAction();

            U.draw(B, static_cast<Square>(fromSquare), validMoves);

            updateGameStatus();

            fromSquare = -1;
        }
    }
}


bool gameController::userActionIsValid(){
    uint8_t clickedSquare = U.getClickedSquare();
    
    if(B.color[clickedSquare] == B.turn) 
        return true;

    if(fromSquare >= 0){
        uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);

        if(validMoves.containsUnflaggedMove(unflaggedMove))
            return true;
        
    }

    return false;
}


// false if move was selecting a piece, true if move a piece
void gameController::manifestUserAction(){
    uint8_t clickedSquare = U.getClickedSquare();

    if(B.color[clickedSquare] == B.turn){
        fromSquare = clickedSquare;
        validMoves.clear();
        E.legalMovesForSquare(B, static_cast<Square>(fromSquare) , validMoves);
        return;
    }

    uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);
    uint16_t move = validMoves.findUnflaggedMove(unflaggedMove);
    if(B.MakeMove(move)){
        fromSquare = -1;
        validMoves.clear();
    }
}

void gameController::updateGameStatus(){
    status = E.checkGameStatus(B);
}