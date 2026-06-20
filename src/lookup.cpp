#include "lookup.h"
#include "masks.h"
#include "utils.h"
#include <vector>

namespace LOOKUP{
    uint64_t PAWN_ATTACKS[2][64] = {{0}};
    uint64_t KING_ATTACKS[64] = {0};
    uint64_t KNIGHT_ATTACKS[64] = {0};
    uint64_t ROOK_ATTACKS[64][4096] = {{0}};
    uint64_t BISHOP_ATTACKS[64][512] = {{0}};
    uint64_t ROOK_OCCUPANCY_MASK[64][4096];
    uint64_t BISHOP_OCCUPANCY_MASK[64][2048];

    /*
        Internal vairables
    */
    

    uint64_t BISHOP_MAGIC[64];
    uint64_t ROOK_MAGIC[64];
    /*
        Leap pieces are easier than slider pieces
    */

    void initialize_king_attacks(){
        for(int i=0; i<64; ++i){
            uint64_t bitboard = 1ULL<<i;

            KING_ATTACKS[i] |= bitboard << 8;
            KING_ATTACKS[i] |= bitboard >> 8;
            KING_ATTACKS[i] |= (bitboard & ERASE_FILE[0]) >> 1;
            KING_ATTACKS[i] |= (bitboard & ERASE_FILE[7]) << 1;

            //diagnoal attacks
            KING_ATTACKS[i] |= ( bitboard & ERASE_FILE[7] ) << 9;
            KING_ATTACKS[i] |= ( bitboard & ERASE_FILE[0] ) << 7;
            KING_ATTACKS[i] |= ( bitboard & ERASE_FILE[0] ) >> 9;
            KING_ATTACKS[i] |= ( bitboard & ERASE_FILE[7] ) >> 7;

        }
    }

    void initialize_knight_attacks(){
        for(int i=0; i<64; ++i){
            uint64_t bitboard = 1ULL<<i;

            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[7]) << 17;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[0]) << 15;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[7]) >> 15;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[0]) >> 17;

            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[6] & ERASE_FILE[7]) << 10;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[6] & ERASE_FILE[7]) >> 6;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[0] & ERASE_FILE[1]) << 6;
            KNIGHT_ATTACKS[i] |= (bitboard & ERASE_FILE[0] & ERASE_FILE[1]) >> 10;

        }
    }


    /*
        Slider pieces 
    */

    void generate_rook_occupancy_masks(){
        for(int i=0; i<64; ++i){
            std::vector<uint64_t> set_bits;
    
            for(int j=0; j<64; ++j)
                if(ROOK_STATIC_MASK[i]& (1ULL<< j)) set_bits.push_back(j);
            
            for(int j=0; j<(1ULL << set_bits.size()); ++j)
                ROOK_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
        }
    }

    void generate_bishop_occupancy_masks(){
        for(int i=0; i<64; ++i){
            std::vector<uint64_t> set_bits;
    
            for(int j=0; j<64; ++j)
                if(BISHOP_STATIC_MASK[i]& (1ULL<< j)) set_bits.push_back(j);
            
            for(int j=0; j<(1ULL << set_bits.size()); ++j)
                BISHOP_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
        }
    }

    void generate_rook_magic_number(){

        for(uint64_t i=0; i<64; ++i){
            bool found = false;
            
            while(!found){
                uint64_t candidate = random_magic();

                std::vector<bool> Occupied(1ULL<<ROOK_STATIC_MASK_LENGTH[i], 0);
                std::vector<uint64_t> Table(1ULL<<ROOK_STATIC_MASK_LENGTH[i], -1);

                for(int j=0; j<(1ULL<<ROOK_STATIC_MASK_LENGTH[i]); ++j){
                    uint64_t Index = (candidate * ROOK_OCCUPANCY_MASK[i][j]) >> (64-ROOK_STATIC_MASK_LENGTH[i]);

                    if(Occupied[Index] == false){
                        Occupied[Index] = true;
                        Table[Index] = generate_groundtruth_rook_occupancy_mask(ROOK_OCCUPANCY_MASK[i][j], i);
                    }else{

                        if(Table[Index] != generate_groundtruth_rook_occupancy_mask(ROOK_OCCUPANCY_MASK[i][j], i))
                            break;
                        

                    }

                    if(i == (1ULL<<ROOK_STATIC_MASK_LENGTH[i])){
                        ROOK_MAGIC[i] = candidate;
                        found = true;
                    }
                }
            }   
        }
    }

    void generate_bishop_magic_number(){
        for(uint64_t i=0; i<64; ++i){
            bool found = false;
            
            while(!found){
                uint64_t candidate = random_magic();

                std::vector<bool> Occupied(1ULL<<BISHOP_STATIC_MASK_LENGTH[i], 0);
                std::vector<uint64_t> Table(1ULL<<BISHOP_STATIC_MASK_LENGTH[i], -1);

                for(int j=0; j<(1ULL<<BISHOP_STATIC_MASK_LENGTH[i]); ++j){
                    uint64_t Index = (candidate * BISHOP_OCCUPANCY_MASK[i][j]) >> (64-BISHOP_STATIC_MASK_LENGTH[i]);

                    if(Occupied[Index] == false){
                        Occupied[Index] = true;
                        Table[Index] = generate_groundtruth_bishop_occupancy_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
                    }else{

                        if(Table[Index] != generate_groundtruth_bishop_occupancy_mask(BISHOP_OCCUPANCY_MASK[i][j], i)){
                            break;
                        }

                    }

                    if(i == (1ULL<<BISHOP_STATIC_MASK_LENGTH[i])){
                        BISHOP_MAGIC[i] = candidate;
                        found = true;
                    }
                }
            }   
        }
    }

    /*
        occupancy mask -> groundtruth attack mask mapping
    */
   
    void generate_rook_attack_table(){
        for(int i=0; i<64; ++i){
            for(int j=0; j<(1ULL<<ROOK_STATIC_MASK_LENGTH[i]); ++j){
                uint64_t groundtruth_attack = generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i);
                uint64_t Index = (ROOK_OCCUPANCY_MASK[i][j] * ROOK_MAGIC[i]) >> (64-__builtin_popcount(ROOK_STATIC_MASK_LENGTH[i]));
                ROOK_ATTACKS[i][Index] = groundtruth_attack;
            }
        }
    }

    void generate_bishop_attack_table(){
        for(int i=0; i<64; ++i){
            for(int j=0; j<(1ULL<<BISHOP_STATIC_MASK_LENGTH[i]); ++j){
                uint64_t groundtruth_attack = generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
                uint64_t Index = (BISHOP_OCCUPANCY_MASK[i][j] & BISHOP_MAGIC[i]) >> (64 - __builtin_popcount(BISHOP_STATIC_MASK_LENGTH[i]));
                BISHOP_ATTACKS[i][Index] = groundtruth_attack;
            }
        }
    }
}

