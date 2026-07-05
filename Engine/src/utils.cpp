#include "utils.h"
#include "bitboard.h"
#include <random>

/*
    Randdom number generator
*/
std::mt19937_64 rng(std::random_device{}());

uint64_t random_magic() {
    return rng() & rng() & rng();
}

uint64_t generate_bitboard_from_position(std::vector<uint8_t>& positions, uint64_t mask){
    uint64_t bitboard{};

    // max static mask length is always less than 20 (14 max possible)
    while(mask){
        bitboard |= 1ULL << positions[__builtin_ctzll(mask)];
        mask ^= 1ULL<<(__builtin_ctzll(mask));
    }
    
    return bitboard;
}


/*
    These next 2 functions take occupancy mask and postion of piece to calculate the nearest blacking
    squares in all allowed directions as a mask.
*/

uint64_t generate_groundtruth_rook_attack_mask(uint64_t occupancy_mask, uint64_t rook){
    uint64_t x = rook%8, y = rook>>3;
    uint64_t attack_mask = 0;

    for(int i=x+1; i<8; ++i){

        attack_mask |= (1ULL<<(i+y*8));
        if(occupancy_mask & (1ULL<<(i+y*8))) break;
    
    }

    for(int i=x-1; i>=0; --i){
        
        attack_mask |= (1ULL<<(i+y*8));
        if(occupancy_mask & (1ULL<<(i+y*8))) break;

    }

    for(int i=y+1; i<8; ++i){

        attack_mask |= (1ULL<<(x+i*8));
        if(occupancy_mask & (1ULL<<(x+i*8))) break;
    
    }

    for(int i=y-1; i>=0; --i){

        attack_mask |= (1ULL<<(x+i*8));
        if(occupancy_mask & (1ULL<<(x+i*8))) break;
    
    }

    return attack_mask; 
}


uint64_t generate_groundtruth_bishop_attack_mask(uint64_t occupancy_mask, uint64_t bishop){
    uint64_t x = bishop%8, y = bishop>>3;
    uint64_t attack_mask = 0;

    // 1. South-West (Down-Left) - Fixed with &&
    for(int i = x-1, j= y-1; i>=0 && j>=0; --i,--j){
        attack_mask |= (1ULL << (i + j * 8));
        if(occupancy_mask & (1ULL << (i+j*8))) break;
    }

    // 2. North-East (Up-Right) - Fixed with &&
    for(int i = x+1, j = y+1; i<8 && j<8; ++i,++j){
        attack_mask |= (1ULL << (i + j * 8));
        if(occupancy_mask & (1ULL << (i + j * 8))) break;
    }

    // 3. North-West (Up-Left) - Fixed iterators, conditions, and bitshift math
    for(int i = x - 1, j = y + 1; i >= 0 && j < 8; --i, ++j){
        attack_mask |= (1ULL << (i + j * 8));
        if(occupancy_mask & (1ULL << (i + j * 8))) break;
    }

    // 4. South-East (Down-Right) - Fixed iterators, conditions, and bitshift math
    for(int i = x + 1, j = y - 1; i < 8 && j >= 0; ++i, --j){
        attack_mask |= (1ULL << (i + j * 8));
        if(occupancy_mask & (1ULL << (i + j * 8))) break;
    }

    return attack_mask; 
}

// uint64_t groundtruth_rook_attack_mask(uint64_t occupancy_mask, uint64_t rook){
//     uint64_t attack_mask = 0;
//     int x = rook%8, y = rook>>3;

//     for(int i = x+1; x <8; ++x){
//         attack_mask |= (1ULL<<(y<<3) + i);

//         if(occupancy_mask)
//     }
// }
