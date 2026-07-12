#include "gameController.h"
#include <iostream>

void gameController::run(){

    U.draw(B, fromSquare, validMoves);

    while(true){
        // manage the destructor for Game conrtoller(future necessary)
        if(U.shouldClose() || status != RUNNING)
            break;


        //continue the running game
        if(B.turn == bot){

            uint16_t move = E.getBestMove(B);
            B.MakeMove(move);
            U.draw(B, fromSquare , validMoves);
            updateGameStatus();
    
            std::cout<< "Engine made a move\n";
        }else{
            
            //listen if user did some action, reiterate if user did not do some action
            if(!U.listenToUserAction())
                continue;

            std::cout<< "Entered Decision loop ";
            //resetListener for ui since we already entered decision loop
            U.resetListener();

            //Invalid actions have no effect on board state
            if(!userActionIsValid())
                continue;

            std::cout<<"User action valid\n";
            manifestUserAction();

            U.draw(B, fromSquare, validMoves);

            updateGameStatus();

        }
    }
}


bool gameController::userActionIsValid(){
    uint8_t clickedSquare = U.getClickedSquare();
    
    if(B.color[clickedSquare] == B.turn) 
        return true;

    if(fromSquare < 64){
        uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);

        if(validMoves.containsUnflaggedMove(unflaggedMove))
            return true;
        
    }

    return false;
}


// false if move was selecting a piece, true if move a piece
void gameController::manifestUserAction(){
    Square clickedSquare{U.getClickedSquare()};

    //Selecting a self color wil always laed to a selecting first square
    if(B.color[clickedSquare] == B.turn){
        fromSquare = clickedSquare;
        validMoves.clear();
        E.legalMovesForSquare(B, fromSquare, validMoves);
        return;
    }

    // if no square is chosen previously and then clicked square is not of same turn,
    // can't be played
    if(fromSquare == NO_SQUARE)
        return;
    
    
    uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);
    uint16_t move = validMoves.findUnflaggedMove(unflaggedMove);
    if(B.MakeMove(move)){
        fromSquare = NO_SQUARE;
        validMoves.clear();

    }
}

void gameController::updateGameStatus(){
    status = E.checkGameStatus(B);
}