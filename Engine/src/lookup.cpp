#include <cstdlib>
#include <vector>
#include <iostream>
#include "lookup.h"
#include "masks.h"
#include "utils.h"

namespace LOOKUP{
    
    uint64_t KING_MOVES[64] = {};
    uint64_t KNIGHT_MOVES[64] = {};
    uint64_t ROOK_MOVES[64][4096] = {};
    uint64_t BISHOP_MOVES[64][512] = {};
    uint64_t PAWN_MOVES[2][64] = {};

    /*
        Internal vairables
    */

    const uint64_t ROOK_MAGIC_NUMBER[64]={
        4647715090327212160ULL ,
        1459167516257419336ULL ,
        1297045772268736544ULL ,
        900724529679564928ULL ,
        360296770578678436ULL ,
        72061992101233160ULL ,
        2449958755635364904ULL ,
        36038903077224576ULL ,
        703688515528832ULL ,
        13581442772656128ULL ,
        9223935270277096576ULL ,
        2744381092218832963ULL ,
        608267442791125248ULL ,
        576742330426523714ULL ,
        1153203001060753920ULL ,
        5836946593131331586ULL ,
        12826674501075451904ULL ,
        1441293168539615232ULL ,
        1189093788161679360ULL ,
        9513020783552643584ULL ,
        6917811602398251008ULL ,
        5189413957915378688ULL ,
        2323861806877526320ULL ,
        72064191174819969ULL ,
        2287553269219328ULL ,
        306279961184960640ULL ,
        1154082593185005584ULL ,
        2251844911890817ULL ,
        4611845451908646912ULL ,
        77124152209771528ULL ,
        1170938119319523336ULL ,
        583221108136755492ULL ,
        1152956963865231504ULL ,
        74904233840640ULL ,
        108368278367256624ULL ,
        38423602072143872ULL ,
        576601506980046848ULL ,
        1125934333763632ULL ,
        9226611269312727043ULL ,
        2310487347411550464ULL ,
        4647750274721546240ULL ,
        598148553293825ULL ,
        9232942736099901472ULL ,
        11538785230177566736ULL ,
        9225623853848887424ULL ,
        291045160347893840ULL ,
        281483576148004ULL ,
        289426956255363073ULL ,
        1194056983401988224ULL ,
        10417679434027925760ULL ,
        4504150727459200ULL ,
        9223389629175070848ULL ,
        4611694816672350336ULL ,
        9224497945352896640ULL ,
        1191228550116615168ULL ,
        9227878664504378880ULL ,
        396316908946739841ULL ,
        4638779089421906434ULL ,
        19929755582474ULL ,
        281543698286637ULL ,
        291045263497303106ULL ,
        81346277463296129ULL ,
        281492190144947ULL ,
        4821369229945858ULL
    };

    const uint64_t BISHOP_MAGIC_NUMBER[64] = {
        162412195450257568ULL ,
        67557327331164176ULL ,
        1127008041963713ULL ,
        2261424839591936ULL ,
        10137634699476992ULL ,
        1297619477332361344ULL ,
        18085935756481808ULL ,
        360870715916297280ULL ,
        729653577164817568ULL ,
        5764627400344469840ULL ,
        254457881154355200ULL ,
        4673064038105120ULL ,
        9008368560079752ULL ,
        297247524161589256ULL ,
        108088596791316498ULL ,
        4646828266226370ULL ,
        1821706066737496576ULL ,
        364793906313166920ULL ,
        4508017068609601ULL ,
        596726967874621440ULL ,
        181269927961968768ULL ,
        4611967495572635648ULL ,
        11552014665228748288ULL ,
        4901183067443953920ULL ,
        218459836101951882ULL ,
        9223970171218297874ULL ,
        4648842915467498240ULL ,
        2359890602889382032ULL ,
        160160361395273730ULL ,
        2310364893070526496ULL ,
        15062294451307317264ULL ,
        1748805168503214872ULL ,
        9224924822152155138ULL ,
        10088454600125335560ULL ,
        11691380401142497844ULL ,
        1874728932369041424ULL ,
        11264926132224256ULL ,
        295552303254077600ULL ,
        23687880658502656ULL ,
        285895170228737ULL ,
        599320843919360ULL ,
        76711294719234176ULL ,
        4796072136280576ULL ,
        9224040677766152448ULL ,
        867013574340421888ULL ,
        171141186470284384ULL ,
        2920585462223471152ULL ,
        10407977622595174464ULL ,
        282308739342864ULL ,
        657829586618286592ULL ,
        56577038463008772ULL ,
        299489383894220800ULL ,
        4620693424948514818ULL ,
        4683748027829453314ULL ,
        18025402282872836ULL ,
        18588430619412480ULL ,
        578857689811011584ULL ,
        4523461773428737ULL ,
        2392539064190976ULL ,
        308532381621551626ULL ,
        6980579528729987648ULL ,
        2475243487360ULL ,
        70403137732672ULL ,
        252944853321777664ULL
    };

    uint64_t ROOK_STATIC_MASK[64] = {0};
    uint64_t BISHOP_STATIC_MASK[64] = {0};
    uint64_t ROOK_STATIC_MASK_LENGTH[64];
    uint64_t BISHOP_STATIC_MASK_LENGTH[64];
    uint64_t ROOK_OCCUPANCY_MASK[64][4096];
    uint64_t BISHOP_OCCUPANCY_MASK[64][1024];
    
    /*
        Leap pieces are easier than slider pieces
    */

    static void initialize_king_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL<<i;

            //single directional attacks
            KING_MOVES[i] |= position << 8;
            KING_MOVES[i] |= position >> 8;
            KING_MOVES[i] |= (position & ERASE_FILE[7]) << 1;
            KING_MOVES[i] |= (position & ERASE_FILE[0]) >> 1;

            //diagnoal attacks
            KING_MOVES[i] |= ( position & ERASE_FILE[7] ) << 9;
            KING_MOVES[i] |= ( position & ERASE_FILE[0] ) << 7;
            KING_MOVES[i] |= ( position & ERASE_FILE[0] ) >> 9;
            KING_MOVES[i] |= ( position & ERASE_FILE[7] ) >> 7;
        }
    }

    static void initialize_knight_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL<<i;

            //2 vertical, 1hirizontal 
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[7]) << 17;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[0]) << 15;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[7]) >> 15;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[0]) >> 17;

            //2 horizontal, 1 vertical
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[6] & ERASE_FILE[7]) << 10;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[6] & ERASE_FILE[7]) >> 6;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[0] & ERASE_FILE[1]) << 6;
            KNIGHT_MOVES[i] |= (position & ERASE_FILE[0] & ERASE_FILE[1]) >> 10;
        }
    }


    static void initialize_pawn_moves(){
        for(int i=0; i<64; ++i){
            uint64_t position = 1ULL << i;
    
            // White diagonal attacks only
            PAWN_MOVES[1][i] |= (position & ERASE_FILE[0]) << 7;
            PAWN_MOVES[1][i] |= (position & ERASE_FILE[7]) << 9;
    
            // Black diagonal attacks only
            PAWN_MOVES[0][i] |= (position & ERASE_FILE[7]) >> 7;
            PAWN_MOVES[0][i] |= (position & ERASE_FILE[0]) >> 9;
        }
        // No pushes or double pushes
    }

    /*
        Slider pieces 
    */

    static void generate_rook_static_masks(){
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
    
    
    static void generate_bishop_static_masks(){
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

    static void generate_rook_occupancy_masks(){
        std::vector<uint8_t> set_bits;
        uint64_t static_mask;

        for(int i=0; i<64; ++i){
            static_mask = ROOK_STATIC_MASK[i];
            
            while(static_mask){
                set_bits.push_back(__builtin_ctzll(static_mask));
                static_mask ^= 1ULL<<(__builtin_ctzll(static_mask));
            }

            for(int j=0; j<1ULL << set_bits.size(); ++j)
                ROOK_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
            set_bits.clear();
        }
    }


    static void generate_bishop_occupancy_masks(){
        std::vector<uint8_t> set_bits;
        uint64_t static_mask;

        for(int i=0; i<64; ++i){
            static_mask = BISHOP_STATIC_MASK[i];

            while(static_mask){
                set_bits.push_back(__builtin_ctzll(static_mask));
                static_mask ^= 1ULL<<(__builtin_ctzll(static_mask));
            }
            
            for(int j=0; j<(1ULL << set_bits.size()); ++j)
                BISHOP_OCCUPANCY_MASK[i][j] |= generate_bitboard_from_position(set_bits, j);
            
            set_bits.clear();
        }
    }

 // Obsolete now that we have generated and used magic numbers.
    
    // void generate_rook_magic_number(){
    //     for(uint8_t i=0; i<64; ++i){
    //         bool found = false;
            
    //         while(!found){
    //             uint64_t candidate = random_magic();

    //             std::vector<bool> Occupied(1ULL<<ROOK_STATIC_MASK_LENGTH[i], 0);
    //             std::vector<uint64_t> Table(1ULL<<ROOK_STATIC_MASK_LENGTH[i], -1);

    //             for(int j=0; j<1ULL<<ROOK_STATIC_MASK_LENGTH[i]; ++j){
    //                 uint64_t Index = (candidate * ROOK_OCCUPANCY_MASK[i][j]) >> (64-ROOK_STATIC_MASK_LENGTH[i]);

    //                 if(Occupied[Index] == false){
    //                     Occupied[Index] = true;
    //                     Table[Index] = generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i);
    //                 }else{
        
    //                     if(Table[Index] != generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i))
    //                         break;
                        
    //                 }

    //                 if(j+1 == (1ULL<<ROOK_STATIC_MASK_LENGTH[i])){
    //                     ROOK_MAGIC_NUMBER[i] = candidate;
    //                     found = true;
    //                 }
    //             }
    //         }   
    //     }
    // }

    // void generate_bishop_magic_number(){
    //     for(uint64_t i=0; i<64; ++i){
    //         bool found = false;
            
    //         while(!found){
    //             uint64_t candidate = random_magic();

    //             std::vector<bool> Occupied(1ULL<<BISHOP_STATIC_MASK_LENGTH[i], 0);
    //             std::vector<uint64_t> Table(1ULL<<BISHOP_STATIC_MASK_LENGTH[i], -1);

    //             for(int j=0; j<(1ULL<<BISHOP_STATIC_MASK_LENGTH[i]); ++j){
    //                 uint64_t Index = (candidate * BISHOP_OCCUPANCY_MASK[i][j]) >> (64-BISHOP_STATIC_MASK_LENGTH[i]);

    //                 if(Occupied[Index] == false){
    //                     Occupied[Index] = true;
    //                     Table[Index] = generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
    //                 }else{

    //                     if(Table[Index] != generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i)){
    //                         break;
    //                     }

    //                 }

    //                 if(j+1 == (1ULL<<BISHOP_STATIC_MASK_LENGTH[i])){
    //                     BISHOP_MAGIC[i] = candidate;
    //                     found = true;
    //                 }
    //             }
    //         }   
    //     }
    // }

    /*
        occupancy mask -> groundtruth attack mask mapping
    */

    static void generate_rook_move_table(){
        for(int i=0; i<64; ++i){
            for(int j=0; j<(1ULL<<ROOK_STATIC_MASK_LENGTH[i]); ++j){
                uint64_t Index = (ROOK_OCCUPANCY_MASK[i][j] * ROOK_MAGIC_NUMBER[i]) >> (64-ROOK_STATIC_MASK_LENGTH[i]);
                ROOK_MOVES[i][Index] = generate_groundtruth_rook_attack_mask(ROOK_OCCUPANCY_MASK[i][j], i);
            }
        }
    }

    static void generate_bishop_move_table(){
        for(int i=0; i<64; ++i){
            for(int j=0; j<(1ULL<<BISHOP_STATIC_MASK_LENGTH[i]); ++j){
                uint64_t Index = (BISHOP_OCCUPANCY_MASK[i][j] * BISHOP_MAGIC_NUMBER[i]) >> (64 - BISHOP_STATIC_MASK_LENGTH[i]);
                BISHOP_MOVES[i][Index] = generate_groundtruth_bishop_attack_mask(BISHOP_OCCUPANCY_MASK[i][j], i);
            }
        }
    }


    uint64_t get_rook_moves(Square square, uint64_t ALL_PIECES){
        uint64_t relevant_blockers = ALL_PIECES & ROOK_STATIC_MASK[square];
        uint64_t Index = (ROOK_MAGIC_NUMBER[square] * relevant_blockers) >> (64-ROOK_STATIC_MASK_LENGTH[square]);
        return ROOK_MOVES[square][Index];
    }


    uint64_t get_bishop_moves(Square square, uint64_t ALL_PIECES){
        uint64_t relevant_blockers = ALL_PIECES & BISHOP_STATIC_MASK[square];
        uint64_t Index = (BISHOP_MAGIC_NUMBER[square] * relevant_blockers) >>(64-BISHOP_STATIC_MASK_LENGTH[square]);
        return BISHOP_MOVES[square][Index];
    }

    uint64_t get_queen_moves(Square square, uint64_t ALL_PIECES){
        return get_bishop_moves(square, ALL_PIECES) | get_rook_moves(square, ALL_PIECES);
    }


    uint64_t get_pawn_moves(Square square, uint64_t FRIENDLY_PIECES, uint64_t ENEMY_PIECES, int turn){
        uint64_t moves = 0;
        uint64_t ALL_PIECES = FRIENDLY_PIECES | ENEMY_PIECES;
        uint64_t pos = 1ULL << square;
    
        // Diagonal capture iff enemy is present
        moves |= PAWN_MOVES[turn][square] & ENEMY_PIECES;
    
        // Single push only if square ahead is empty
        uint64_t single_push = (turn == 1) ? (pos << 8) : (pos >> 8);
        single_push &= ~ALL_PIECES;
        moves |= single_push;
    
        // Double push iff single push possible and on starting rank
        if(single_push){
            uint64_t double_push = (turn == 1) ? (single_push<<8) : (single_push>>8);
            uint64_t start_rank  = (turn == 1) ? KEEP_RANK[1] : KEEP_RANK[6];
            if(pos & start_rank)
                moves |= double_push & (~ALL_PIECES);
        }

        return moves;
    }


    uint64_t pseudo_legal_moves(uint64_t LOOKUP_TABLE_MOVES, uint64_t FRIENDLY_PIECES){
        return LOOKUP_TABLE_MOVES & (~FRIENDLY_PIECES);
    }

    void init(){
        initialize_king_moves();
        // std::cout << "Initialized king attack table\n";
        initialize_knight_moves();
        // std::cout << "Initialized knight attack table\n";
        initialize_pawn_moves();
        // std::cout << "Initialized pawn attack table\n";
       
        generate_rook_static_masks();
        // std::cout<< "Initialized rook static masks\n";
        generate_bishop_static_masks();
        // std::cout<< "Initialized bishop static masks\n";
        generate_rook_occupancy_masks();
        // std::cout<< "Initialized rook occupancy masks\n";
        generate_bishop_occupancy_masks();
        // std::cout<<"Initialized bishop occupancy masks\n";
        // generate_bishop_magic_number();
        // generate_rook_magic_number();
        generate_rook_move_table();
        // std::cout<< "Initialized rook attack table\n";
        generate_bishop_move_table();
        // std::cout << "Initialized bishop attack table\n";
    }
}