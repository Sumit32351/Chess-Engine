#include "masks.h"
#include <vector>

uint64_t ROOK_STATIC_MASK[64] = {0};
uint64_t BISHOP_STATIC_MASK[64] = {0};
uint64_t QUEEN_STATIC_MASK[64] = {0};


void generate_rook_static_masks(){
    for(int i=0; i<64; ++i){
        int x = i%8, y = i>>3;

        for(int j=1; j<7; ++j)
            ROOK_STATIC_MASK[i] |= 1ULL << (j+ (y<<8));

        for(int j=1; j<7; ++j)
            ROOK_STATIC_MASK[i] |= 1ULL << (x + (j<<3));
        
        ROOK_STATIC_MASK[i] &= ALL^(1ULL<<i);
        ROOK_STATIC_MASK_LENGTH[i] = __builtin_popcount(ROOK_STATIC_MASK[i]);
    }
}


void generate_bishop_static_masks(){
    for(int i=0; i<64; ++i){
        int x = i%8, y = i>>3;

        for(int j=-7; j<7; ++j){
            if(x+j >= 1 && x+j <= 7 && y+j >=1 && y+j <= 7)
                BISHOP_STATIC_MASK[i] |= (1ULL << (x+j + (y+j)<<3));

            if(x-j >= 1 && x-j <= 7 && y+j >=1 && y+j <= 7)
                BISHOP_STATIC_MASK[i] |= (1ULL << (x-j + (y+j)<<3));
        }

        BISHOP_STATIC_MASK[i] &= ALL^(1ULL << i);
        BISHOP_STATIC_MASK_LENGTH[i] = __builtin_popcount(BISHOP_STATIC_MASK[i]);
    }
}


void generate_queen_static_masks(){
    for(int i=0; i<64; ++i) 
        QUEEN_STATIC_MASK[i] = ROOK_STATIC_MASK[i] | BISHOP_STATIC_MASK[i];

}

