#include "gameController.h"
#include <iostream>

void gameController::run(){

    U.draw(B, fromSquare, validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));

    while(true){
        // manage the destructor for Game conrtoller(future necessary)
        if(U.shouldClose() || status != RUNNING)
            break;


        //continue the running game
        if(B.turn == bot){
            
            uint16_t move = E.getBestMove(B);
            B.MakeMove(move);
            U.draw(B, fromSquare , validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));
            updateGameStatus();

            std::cout<< "Engine made a move\n";

        }else{

            //listen if user did some action, reiterate if user did not do some action
            if(!U.listenToUserAction())
                continue;

            //resetListener for ui since we already entered decision loop
            U.resetListener();

            if(awaitingPromotion){
                resolvePromotionSelection();
            } else {
                //Invalid actions have no effect on board state
                if(!userActionIsValid())
                    continue;

                std::cout<<"User action valid\n";
                manifestUserAction();
            }
            std::cout<<"User made an action\n";

            U.draw(B, fromSquare, validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));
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

    // Promotions always come in a group of (up to) 4 flagged variants for the
    // same from/to square - pause and let the player pick instead of guessing.
    if((move & flag_mask) >= PROMOTE_TO_KNIGHT){
        promotionMoves.clear();
        for(int i = 0; i < validMoves.size(); ++i){
            if((validMoves[i] & (from_mask | to_mask)) == unflaggedMove)
                promotionMoves.push_back(validMoves[i]);
        }
        promotionSquare = clickedSquare;
        awaitingPromotion = true;
        return;
    }

    if(B.MakeMove(move)){
        fromSquare = NO_SQUARE;
        validMoves.clear();

    }
}

PieceType gameController::promotionChoiceForClick(Square clicked) const{
    static const PieceType order[4] = {QUEEN, ROOK, BISHOP, KNIGHT};

    int col = promotionSquare % 8;
    if(clicked % 8 != col)
        return NONE;

    int destRow = promotionSquare / 8;
    int clickedRow = clicked / 8;
    int offset = (B.turn == WHITE) ? (destRow - clickedRow) : (clickedRow - destRow);

    if(offset < 0 || offset > 3)
        return NONE;

    return order[offset];
}

void gameController::resolvePromotionSelection(){
    Square clickedSquare{U.getClickedSquare()};
    PieceType chosen = promotionChoiceForClick(clickedSquare);

    if(chosen != NONE){
        for(int i = 0; i < promotionMoves.size(); ++i){
            Flag flag = static_cast<Flag>(promotionMoves[i] & flag_mask);
            PieceType flagPiece = NONE;

            switch(flag){
                case PROMOTE_TO_QUEEN:
                case CAPTURE_PROMOTE_TO_QUEEN:
                    flagPiece = QUEEN; break;
                case PROMOTE_TO_ROOK:
                case CAPTURE_PROMOTE_TO_ROOK:
                    flagPiece = ROOK; break;
                case PROMOTE_TO_BISHOP:
                case CAPTURE_PROMOTE_TO_BISHOP:
                    flagPiece = BISHOP; break;
                case PROMOTE_TO_KNIGHT:
                case CAPTURE_PROMOTE_TO_KNIGHT:
                    flagPiece = KNIGHT; break;
                default:
                    break;
            }

            if(flagPiece == chosen){
                B.MakeMove(promotionMoves[i]);
                break;
            }
        }
    }

    // Whether resolved or cancelled (click landed outside the menu), the
    // pending selection is done and the piece is deselected either way.
    awaitingPromotion = false;
    fromSquare = NO_SQUARE;
    validMoves.clear();
    promotionMoves.clear();
}

void gameController::updateGameStatus(){
    status = E.checkGameStatus(B);
}