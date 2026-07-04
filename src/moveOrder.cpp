#include "moveOrder.h"

void generateMoveValues(){
    for(int i=0; i<6; ++i){
        for(int j=0 ; j<6; ++j)
            moveOrder[i][j] = 10*PIECE_VALUE[j] - PIECE_VALUE[i];
    }
}