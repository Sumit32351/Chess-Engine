#include <cstdlib>
#include <vector>
#include <iostream>
#include "lookup.h"
#include "masks.h"
#include "utils.h"

namespace LOOKUP{
    
    uint64_t KING_ATTACKS[64] = {0};
    uint64_t KNIGHT_ATTACKS[64] = {0};
    uint64_t ROOK_ATTACKS[64][4096] = {{0}};
    uint64_t BISHOP_ATTACKS[64][512] = {{0}};
    uint64_t PAWN_ATTACKS[2][64] = {{0}};
    /*
        Internal vairables
    */

    uint64_t BISHOP_MAGIC[64];
    uint64_t ROOK_MAGIC[64];
    uint64_t ROOK_STATIC_MASK[64] = {0};
    uint64_t BISHOP_STATIC_MASK[64] = {0};
    uint64_t ROOK_STATIC_MASK_LENGTH[64];
    uint64_t BISHOP_STATIC_MASK_LENGTH[64];
    uint64_t ROOK_OCCUPANCY_MASK[64][4096];
    uint64_t BISHOP_OCCUPANCY_MASK[64][1024];
    
    /*
        Leap pieces are easier than slider pieces
    */

    void initialize_king_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL<<i;

            //single directional attacks
            KING_ATTACKS[i] |= position << 8;
            KING_ATTACKS[i] |= position >> 8;
            KING_ATTACKS[i] |= (position & ERASE_FILE[7]) << 1;
            KING_ATTACKS[i] |= (position & ERASE_FILE[0]) >> 1;

            //diagnoal attacks
            KING_ATTACKS[i] |= ( position & ERASE_FILE[7] ) << 9;
            KING_ATTACKS[i] |= ( position & ERASE_FILE[0] ) << 7;
            KING_ATTACKS[i] |= ( position & ERASE_FILE[0] ) >> 9;
            KING_ATTACKS[i] |= ( position & ERASE_FILE[7] ) >> 7;
        }
    }

    void initialize_knight_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL<<i;

            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[7]) << 17;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[0]) << 15;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[7]) >> 15;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[0]) >> 17;

            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[6] & ERASE_FILE[7]) << 10;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[6] & ERASE_FILE[7]) >> 6;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[0] & ERASE_FILE[1]) << 6;
            KNIGHT_ATTACKS[i] |= (position & ERASE_FILE[0] & ERASE_FILE[1]) >> 10;

        }
    }

    void initialize_pawn_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL<<i;

            // white pawn attacks
            PAWN_ATTACKS[1][i] |= position << 8;
            PAWN_ATTACKS[1][i] |= (position & ERASE_FILE[0]) << 7;
            PAWN_ATTACKS[1][i] |= (position & ERASE_FILE[7]) << 9;


            //black pawn attacks
            PAWN_ATTACKS[0][i] |= position >> 8;
            PAWN_ATTACKS[0][i] |= (position & ERASE_FILE[7]) >> 7;
            PAWN_ATTACKS[0][i] |= (position & ERASE_FILE[0]) >> 9;
        }

        //double pawn push
        for(int i=0; i<8; ++i){
            PAWN_ATTACKS[0][48+i] |= 1ULL<<(32+i);
            PAWN_ATTACKS[1][8+i] |= 1ULL<<(24+i);
        }
    }

    /*
        Slider pieces 
    */

    void generate_rook_static_masks(){
        for(int i=0; i<64; ++i){
            int x = i%8, y = i>>3;
    
            for(int j=1; j<7; ++j)
                ROOK_STATIC_MASK[i] |= 1ULL << (j+ (y<<3));
    
            for(int j=1; j<7; ++j)
                ROOK_STATIC_MASK[i] |= 1ULL << (x + (j<<3));
            
            ROOK_STATIC_MASK[i] &= ALL^(1ULL<<i); // remove current piece poition occupancy
            ROOK_STATIC_MASK_LENGTH[i] = __builtin_popcountll(ROOK_STATIC_MASK[i]);
        }
    }
    
    
    void generate_bishop_static_masks(){
        for(int i=0; i<64; ++i){
            int x = i%8, y = i>>3;
    
            for(int j=-7; j<7; ++j){
                if(x+j >= 1 && x+j < 7 && y+j >=1 && y+j < 7)
                    BISHOP_STATIC_MASK[i] |= 1ULL << (x+j + ((y+j)<<3));
    
                if(x-j >= 1 && x-j < 7 && y+j >=1 && y+j < 7)
                    BISHOP_STATIC_MASK[i] |= 1ULL << (x-j + ((y+j)<<3));
            }
    
            BISHOP_STATIC_MASK[i] &= ALL^(1ULL << i);
            BISHOP_STATIC_MASK_LENGTH[i] = __builtin_popcountll(BISHOP_STATIC_MASK[i]);
        }
    }

    void generate_rook_occupancy_masks(){
        for(int i=0; i<64; ++i){
            std::vector<uint8_t> set_bits;
    
            for(uint8_t j=0; j<64; ++j)
                if(ROOK_STATIC_MASK[i]& (1ULL<< j)) set_bits.push_back(j);
            
            for(int j=0; j<(1ULL << set_bits.size()); ++j)
                ROOK_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
        }
    }

    void generate_bishop_occupancy_masks(){
        for(int i=0; i<64; ++i){
            std::vector<uint8_t> set_bits;
    
            for(uint8_t j=0; j<64; ++j)
                if(BISHOP_STATIC_MASK[i]& (1ULL<< j)) set_bits.push_back(j);
            
            for(int j=0; j<(1ULL << set_bits.size()); ++j)
                BISHOP_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
        }
    }

    
    void generate_rook_magic_number(){

        for(uint8_t i=0; i<64; ++i){
            bool found = false;
            
            while(!found){
                uint64_t candidate = random_magic();

                std::vector<bool> Occupied(1ULL<<ROOK_STATIC_MASK_LENGTH[i], 0);
                std::vector<uint64_t> Table(1ULL<<ROOK_STATIC_MASK_LENGTH[i], -1);

                for(int j=0; j<(1ULL<<ROOK_STATIC_MASK_LENGTH[i]); ++j){
                    uint64_t Index = (candidate * ROOK_OCCUPANCY_MASK[i][j]) >> (64-ROOK_STATIC_MASK_LENGTH[i]);

                    if(Occupied[Index] == false){
                        Occupied[Index] = true;
                        Table[Index] = generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i);
                    }else{

                        if(Table[Index] != generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i))
                            break;
                        
                    }

                    if(j+1 == (1ULL<<ROOK_STATIC_MASK_LENGTH[i])){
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
                        Table[Index] = generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
                    }else{

                        if(Table[Index] != generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i)){
                            break;
                        }

                    }

                    if(j+1 == (1ULL<<BISHOP_STATIC_MASK_LENGTH[i])){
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
                uint64_t Index = (ROOK_OCCUPANCY_MASK[i][j] * ROOK_MAGIC[i]) >> (64-ROOK_STATIC_MASK_LENGTH[i]);
                ROOK_ATTACKS[i][Index] = generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i);
            }
        }
    }

    void generate_bishop_attack_table(){
        for(int i=0; i<64; ++i){
            for(int j=0; j<(1ULL<<BISHOP_STATIC_MASK_LENGTH[i]); ++j){
                uint64_t Index = (BISHOP_OCCUPANCY_MASK[i][j] & BISHOP_MAGIC[i]) >> (64 - BISHOP_STATIC_MASK_LENGTH[i]);
                BISHOP_ATTACKS[i][Index] = generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
            }
        }
    }


    uint64_t generate_rook_attack(uint8_t piece, uint64_t ALL_PIECES){
        uint64_t relevant_blockers = ALL_PIECES & ROOK_STATIC_MASK[piece];
        uint64_t Index = (ROOK_MAGIC[piece] * relevant_blockers) >> (64-ROOK_STATIC_MASK_LENGTH[piece]);
        return ROOK_ATTACKS[piece][Index];
    }


    uint64_t generate_bishop_attack(uint8_t piece, uint64_t ALL_PIECES){
        uint64_t relevant_blockers = ALL_PIECES & BISHOP_STATIC_MASK[piece];
        uint64_t Index = (BISHOP_MAGIC[piece] * relevant_blockers) >(64-BISHOP_STATIC_MASK_LENGTH[piece]);
        return BISHOP_ATTACKS[piece][Index];
    }

    uint64_t generate_queen_attack(uint8_t piece, uint64_t ALL_PIECES){
        return generate_bishop_attack(piece, ALL_PIECES) | generate_rook_attack(piece, ALL_PIECES);
    }


    uint64_t pawn_pseudo_legal_attack(uint8_t piece, uint64_t FRIENDLY_PIECES, uint64_t ENEMY_PIECES, bool turn){
        // move possible iff there is enemy piece/no piece
        uint64_t legal_moves = PAWN_ATTACKS[turn][piece] & (~FRIENDLY_PIECES);
        
        // step forward moves if the piece there is not black
        if(turn == 0){
            legal_moves &= ~((piece >> 8) & ENEMY_PIECES);  //enemy piece not present at that 
            legal_moves &= (~(piece >> 16) & ENEMY_PIECES) & (~((piece >> 8) & ENEMY_PIECES)); // enemy piece not at 
        } else {
            legal_moves &= ~((piece << 8) & ENEMY_PIECES);
            legal_moves &= ~((piece <<16)  & ENEMY_PIECES) & (~((piece << 8) & ENEMY_PIECES));
        }

        return legal_moves;
    }

    uint64_t pseudo_legal_attack(u_int64_t TABLE_ATTACK, uint64_t FRIENDLY_PIECES){
        return TABLE_ATTACK & (~FRIENDLY_PIECES);
    }    

    void init(){
        initialize_king_moves();
        std::cout << "Initialized king attack table\n";
        initialize_knight_moves();
        std::cout << "Initialized knight attack table\n";
        initialize_pawn_moves();
        std::cout << "Initialized pawn attack table\n";
        generate_rook_static_masks();
        std::cout<< "Initialized rook static masks\n";
        generate_bishop_static_masks();
        std::cout<< "Initialized bishop static masks\n";
        generate_rook_occupancy_masks();
        std::cout<< "Initialized rook occupancy masks\n";
        generate_bishop_occupancy_masks();
        std::cout<<"Initialized bishop occupancy masks\n";
        generate_rook_magic_number();
        std::cout<<"Initialized rook magic number\n";
        generate_bishop_magic_number();
        std::cout<<"Initialized bishop magic number\n";
        generate_rook_attack_table();
        std::cout<< "Initialized rook attack tables\n";
        generate_bishop_attack_table();
        std::cout << "Initialized bishop attack tables\n";
    }
}