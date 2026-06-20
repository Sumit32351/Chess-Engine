#include "legal.h"
#include "board.h"

bool isValid(int posX, int posY) {
    if (posX >= 0 && posX < 8 && posY >= 0 && posY < 8)
      return true;
      
    return false;
}

bool blocked(int x, int y){
    if(board[x][y].color != NO_COLOR) return  true;
    return false;
}