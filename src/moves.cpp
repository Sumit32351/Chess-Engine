#include <vector>
#include <utility>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "board.h"
#include "constants.h"
#include "variables.h"
#include "moves.h"
#include "legal.h"
#include "piece.h"
#include "shader.h"

using namespace std;

void flipTurns(){
  turn = (turn == Color::WHITE? Color::BLACK : Color::WHITE); 
  return;
}

bool areOppositeColors(const Piece& a, const Piece& b){
    if(a.color != NO_COLOR && b.color != NO_COLOR && a.color != b.color) return  true;
    return false;
}

void showPromotionMenu(){
    for(int i=0; i<8; ++i){
      for(int j=0; j<8; ++j)
        if(j != promotionCol){
            int renderRow = BOARD_SIZE - 1 - i;
            drawHighlight(pieceShader, j, renderRow, 0.0f,  0.0f, 0.0f);
        }
    }

    Piece& piece = board[selectedRow][selectedCol];

    // 2. White circle squares in promo column
    PieceType opts[] = {QUEEN, kROOK, BISHOP, KNIGHT};
    int startRow = (piece.color == WHITE) ? 0 : 7;
    int dir      = (piece.color == WHITE) ? +1 : -1;
    
    for(int i = 0; i < 4; i++){
        int logicalRow = startRow + dir * i;
        int renderRow = BOARD_SIZE - 1 - logicalRow;
        drawHighlight(boardShader, promotionCol, renderRow, 1.0f, 1.0f, 1.0f); // white bg
        drawPiece(pieceShader, textures[{opts[i], piece.color}], promotionCol, renderRow);
    }
}


void generateValidPawnMoves(){
    int bRow = selectedRow, bCol = selectedCol;
    
    //shallow copy is enough
    Piece piece = board[bRow][bCol];
    int direction = piece.color == Color ::WHITE ? -1:1;

    //Single step forward
    if(!blocked(bRow+1*direction,bCol)){
        validMoves.push_back({bRow+1*direction, bCol});
        //2 step forward

        if(direction == 1 && bRow == 1 && !blocked(bRow+2, bCol)){
            validMoves.push_back({bRow+2, bCol});
        }
        
        if(direction == -1 && bRow == 6 && !blocked(bRow-2, bCol)){
            validMoves.push_back({bRow-2, bCol});
        }
    }
    
    //Capture 

    if(isValid(bRow+1*direction,bCol-1) && areOppositeColors(board[bRow+1*direction][bCol-1], piece)){
        validMoves.push_back({bRow+1*direction,bCol-1});
    }

    if(isValid(bRow+1*direction,bCol+1) && areOppositeColors(board[bRow+1*direction][bCol+1], piece)){
        validMoves.push_back({bRow+1*direction,bCol+1});
    } 


    
    if(enPassant){
        int dir = piece.color == BLACK ? 1:-1;
        if(bRow+dir == enPassantRow && (bCol-1 == enPassantCol || bCol+1 == enPassantCol)) validMoves.push_back({enPassantRow,enPassantCol});
    }
}

// selectedRow/selectedCol and validMoves all use board space:
//   row=0 is black's back rank (top of screen), row=7 is white's back rank
//   (bottom).
void generateValidMoves(){
    // Board space — no conversion needed
    int bRow = selectedRow;
    int bCol = selectedCol;
    Piece &selectedPiece = board[bRow][bCol];
  
    if (selectedPiece.type == PAWN){
      generateValidPawnMoves();
      return;
    }
    
    //slide pieces
    if (selectedPiece.type == QUEEN || selectedPiece.type == kROOK || selectedPiece.type == qROOK || selectedPiece.type == BISHOP) {
      for (auto it : validJumps[selectedPiece.type]) {
        bool occupied = false;
        int counter = 1 ;
        while (isValid(bRow + it.first * counter, bCol + it.second * counter) && !occupied){
            int tgtRow = bRow + it.first * counter;
            int tgtCol = bCol + it.second * counter;
            Piece target = board[tgtRow][tgtCol];
    
            if (target.type != NONE){
                occupied = true;
                if (target.color != selectedPiece.color) // enemy only
                    validMoves.push_back({tgtRow, tgtCol});
            }else{
                validMoves.push_back({tgtRow, tgtCol}); // empty square
            }
            counter++;
        }
      }
    }else{
      // King and Knight(jump pieces)
      for (auto it : validJumps[selectedPiece.type]) {
        int tgtRow = bRow + it.first;
        int tgtCol = bCol + it.second;
        if (isValid(tgtRow, tgtCol)) {
          Piece target = board[tgtRow][tgtCol];
          if (target.color != selectedPiece.color) // empty or enemy
            validMoves.push_back({tgtRow, tgtCol});
        }
      }

        if(selectedPiece.type == KING){
            if(selectedPiece.color == BLACK){
                if(bCastle[0] && board[0][2].type == NONE && board[0][1].type == NONE && board[0][3].type == NONE){
                    validMoves.push_back({0,2});
                }

                if(bCastle[1] && board[0][5].type == NONE && board[0][6].type == NONE){
                    validMoves.push_back({0,6});
                }
            }

            if(selectedPiece.color == WHITE){
                if(wCastle[0] && board[7][1].type == NONE && board[7][2].type == NONE && board[7][3].type == NONE ){
                    validMoves.push_back({7,2});
                }

                if(bCastle[1] && board[7][5].type == NONE && board[7][6].type == NONE){
                    validMoves.push_back({7,6});
                }
            }
        }
    }
}