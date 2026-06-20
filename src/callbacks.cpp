#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <algorithm>
#include "constants.h"
#include "variables.h"
#include "board.h"
#include "moves.h"
#include "callbacks.h"

using namespace std;


//convert input coordinates into board coordinates
void convertToBoardSpace(GLFWwindow *window){
    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    // Screen pixel (0,0) is top-left; board row 0 is also the top rank (black).
    int col = (int)(mouseX / (WINDOW_WIDTH / BOARD_SIZE));
    int row = (int)(mouseY / (WINDOW_HEIGHT / BOARD_SIZE));
    bCol = max(0, min(7, col));
    bRow = max(0, min(7, row));
    return;
}

void selectPiece(){
    Piece &selectedSquare = board[bRow][bCol];
    if(selectedSquare.color != turn){
        cerr<<"Invalid selection\n";
        return;
    }

    validMoves.clear();
    selectedRow = bRow;
    selectedCol = bCol;
    pieceSelected = true;
    generateValidMoves();
    printf("Selected piece at (%d,%d)\n", selectedRow, selectedCol);
    return;
}


void movePiece(){
  Piece &selectedSquare = board[bRow][bCol];
  Piece &selectedPiece = board[selectedRow][selectedCol];

    if (find(validMoves.begin(), validMoves.end(), make_pair(bRow, bCol)) != validMoves.end()) {          
        if(selectedPiece.type == PAWN){
            if(bRow == 0 || bRow == 7){
                isPromote = true;
                promotionRow = bRow;
                promotionCol = bCol;
                enPassant = false;
                return;
            }
        }

        //Castling logic
        if(selectedPiece.type == KING){
            if(selectedPiece.color == BLACK){
                if(bCastle[0] && bRow == 0 && bCol == 2){
                    board[0][2] = board[0][4];
                    board[0][3] = board[0][0];
                    board[0][0] = {PieceType::NONE, Color::NO_COLOR};
                    board[0][4] = {PieceType::NONE, Color::NO_COLOR};
                    pieceSelected = false;
                    flipTurns();
                    bCastle = {false, false};
                    printf("Castled at at (%d,%d)\n", bRow, bCol);
                    enPassant = false;
                    return;
                }
                
                if(bCastle[1] && bRow == 0 && bCol == 6){
                    board[0][6] = board[0][4];
                    board[0][5] = board[0][7];
                    board[0][4] = {PieceType::NONE, Color::NO_COLOR};
                    board[0][7] = {PieceType::NONE, Color::NO_COLOR};
                    pieceSelected = false;
                    bCastle = {false, false};
                    flipTurns();
                    printf("Castled at (%d,%d)\n", bRow, bCol);
                    enPassant = false;
                    return;
                }
            }else{
                if(wCastle[0] && bRow == 7 && bCol == 2){
                    board[7][2] = board[7][4];
                    board[7][3] = board[7][0];
                    board[7][0] = {PieceType::NONE, Color::NO_COLOR};
                    board[7][4] = {PieceType::NONE, Color::NO_COLOR};
                    pieceSelected = false;
                    wCastle = {false, false};
                    flipTurns();
                    enPassant = false;
                    printf("Castled at (%d,%d)\n", bRow, bCol);
                    return;
                }
                
                if(bCastle[1] && bRow == 7 && bCol == 6){
                    board[7][6] = board[7][4];
                    board[7][5] = board[7][7];
                    board[7][4] = {PieceType::NONE, Color::NO_COLOR};
                    board[7][7] = {PieceType::NONE, Color::NO_COLOR};
                    pieceSelected = false;
                    wCastle = {false, false};
                    flipTurns();
                    enPassant = false;
                    printf("Castled at (%d,%d)\n", bRow, bCol);
                    return;
                }
            }
        }

        if(selectedPiece.type == kROOK || selectedSquare.type == kROOK){
            if(selectedPiece.color == BLACK)
                bCastle[1] = false;
            else 
                wCastle[1] = false;
        }

        if(selectedPiece.type == qROOK || selectedSquare.type == qROOK){
            if(selectedPiece.color == BLACK)
                bCastle[0] = false;
            else 
                wCastle[0] = false;
        }

        if(selectedPiece.type == KING){
            if(selectedPiece.color == BLACK)
                bCastle={false, false};
            else    
                wCastle = {false, false};
        }

        if(enPassant){
            int direction = selectedPiece.color == BLACK ? 1:-1;
            if(bRow == enPassantRow && bCol == enPassantCol && selectedPiece.type == PAWN){
                board[enPassantRow-direction][enPassantCol] = {NONE, NO_COLOR};
            }
        }

        selectedSquare = selectedPiece;
        selectedPiece = {NONE, NO_COLOR};

        enPassant = false;
        

        //en passant sqaure markers
        if(selectedSquare.type == PAWN){
            if(selectedSquare.color == WHITE){
                if(selectedRow == 6 && bRow == 4){
                    enPassant = true;
                    enPassantRow = 5;
                    enPassantCol = bCol;
                }
            }
    
            if(selectedSquare.color== BLACK){
                if(selectedRow == 1 && bRow == 3){
                    enPassant = true;
                    enPassantRow = 2;
                    enPassantCol = bCol;
                }
            }
        }
        
        
        pieceSelected = false;
        flipTurns();
        printf("Placed a piece at (%d,%d)\n", bRow, bCol);

    }else
        selectPiece();

}


void promotePiece(){
    Piece &firstPiece = board[selectedRow][selectedCol];
    Piece &destinationSquare = board[promotionRow][promotionCol];

    if(bCol != promotionCol){
        cerr << "Wrong column selected\n";
        return;
    }

    int startIndex = (firstPiece.color == Color::WHITE ? 0 : 7);  // logical row for promotion
    int direction = (firstPiece.color == Color::WHITE ? 1 : -1);   // logical direction
    
    if((direction == 1 && bRow <= 3) || (direction == -1 && bRow >= 4)){
      
        destinationSquare = firstPiece;
        firstPiece = {PieceType::NONE, Color::NO_COLOR};

        if(bRow == startIndex)
            destinationSquare.type  = PieceType::QUEEN;
        else if(bRow == startIndex+direction)
            destinationSquare.type = PieceType::kROOK;
        else if(bRow == startIndex+2*direction)
            destinationSquare.type = PieceType::BISHOP;
        else
            destinationSquare.type = PieceType::KNIGHT;
        
        isPromote = false;
        pieceSelected = false;
        validMoves.clear();
        flipTurns();
        return;
    }
}



void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        convertToBoardSpace(window);
        
        // note move validation is perform individually by each function, promotePiece is called
        // after validation only
        if(pieceSelected){
            if(isPromote)
                promotePiece();
            else  
                movePiece();
        }
        else
            selectPiece();

    }
}