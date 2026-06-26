#include "moveGenerator.h"
#include "lookup.h"
#include "masks.h"
#include "iostream"
#include <vector>

/*
Flag values : 
    0000 (0): Quiet Move

    0001 (1): Double Pawn Push

    0010 (2): King-side Castle

    0011 (3): Queen-side Castle

    0100 (4): Standard Capture

    0101 (5): En Passant Capture

    1000 to 1111 (8-15): Knight/Bishop/Rook/Queen Promotions (handling both quiet promotions and capture-promotions).
*/

// Note that the flag is note set yet.
// done use branch instruction as they waste cpu cycles.

template <int PieceType>
void generate_piecewise_moves(const BitBoard& bitboard, MoveList& moves_list){
    uint64_t pieces = bitboard.bitboards[bitboard.turn][PieceType];
    uint64_t friendly_pieces = bitboard.PIECES[bitboard.turn];
    uint64_t enemy_pieces = bitboard.PIECES[1-bitboard.turn];
   
    while(pieces){
        uint8_t from = __builtin_ctzll(pieces);
        uint64_t attacks = 0;

        if constexpr (PieceType == ROOK)
            attacks = LOOKUP::pseudo_legal_attack(LOOKUP::generate_rook_attack(from, bitboard.ALL_PIECES), friendly_pieces);

        else if constexpr(PieceType == BISHOP)
            attacks = LOOKUP::pseudo_legal_attack(LOOKUP::generate_bishop_attack(from, bitboard.ALL_PIECES), friendly_pieces);

        else if constexpr (PieceType == QUEEN)
            attacks =  LOOKUP::pseudo_legal_attack(LOOKUP::generate_bishop_attack(from, bitboard.ALL_PIECES), friendly_pieces)|
            LOOKUP::pseudo_legal_attack(LOOKUP::generate_rook_attack(from, bitboard.ALL_PIECES), friendly_pieces);

        else if constexpr (PieceType == KNIGHT)
            attacks = LOOKUP::pseudo_legal_attack(LOOKUP::KNIGHT_ATTACKS[from], friendly_pieces);

        else{
            attacks = LOOKUP::pseudo_legal_attack(LOOKUP::KING_ATTACKS[from], friendly_pieces);

            // castling is not included in king attacks so we dont need to xor it with exsiting movable squares. 
            if(bitboard.turn == 0)
            {
                if((bitboard.castling_rights&(1ULL)) && !(bitboard.ALL_PIECES & (QUEEN_SIDE_CASTLE_NOT_POSSIBLE<<56)) && 
                    !bitboard.is_square_attacked(E8,0)  &&  !bitboard.is_square_attacked(D8, 0)  && 
                    !bitboard.is_square_attacked(C8,0)   
                )

                    moves_list.push_back(encode_move(60, 58, QUEEN_SIDE_CASTLE));
                

                if( (bitboard.castling_rights&2ULL) && !(bitboard.ALL_PIECES & (KING_SIDE_CASTLE_NOT_POSSIBLE<<56)) && 
                    !bitboard.is_square_attacked(E8,0)  &&  !bitboard.is_square_attacked(F8, 0)  && 
                    !bitboard.is_square_attacked(G8,0)    
                )

                    moves_list.push_back(encode_move(60, 62, KING_SIDE_CASTLE));
                
            }
            else
            {
                if((bitboard.castling_rights&(4ULL)) && !(bitboard.ALL_PIECES & QUEEN_SIDE_CASTLE_NOT_POSSIBLE) &&
                    !bitboard.is_square_attacked(E1,1)  &&  !bitboard.is_square_attacked(D1,1)  && 
                    !bitboard.is_square_attacked(C1,1)
                )
                    moves_list.push_back(encode_move(4, 2, QUEEN_SIDE_CASTLE));


                if((bitboard.castling_rights&(8ULL)) && !(bitboard.ALL_PIECES & KING_SIDE_CASTLE_NOT_POSSIBLE) && 
                    !bitboard.is_square_attacked(E1,1)  &&  !bitboard.is_square_attacked(F1, 1)  && 
                    !bitboard.is_square_attacked(G1,1) 
                )
                    moves_list.push_back(encode_move(4, 6, KING_SIDE_CASTLE));
                
            }
        }
        
        uint8_t to = 0;
        uint64_t capture_squares = attacks & enemy_pieces, empty_squares = attacks ^ capture_squares;
        while(capture_squares){
            to = __builtin_ctzll(capture_squares);
            moves_list.push_back(encode_move(from, to, STANDARD_CAPTURE));
            capture_squares ^= 1ULL<<to;
        }

        while(empty_squares){
            to = __builtin_ctzll(empty_squares);
            moves_list.push_back(encode_move(from, to, QUIET_MOVE));
            empty_squares ^= 1ULL<<to;
        }

        pieces ^= 1ULL<<from;
    }
}


void generate_pawn_moves(const BitBoard& bitboard, MoveList& moves_list){
    uint64_t pawns = bitboard.bitboards[bitboard.turn][PAWN];
    uint8_t piece, to, from;
    uint64_t attacks;

    while(pawns){
        from = __builtin_ctzll(pawns);
        attacks = LOOKUP :: pawn_pseudo_legal_moves(from, bitboard.PIECES[bitboard.turn], bitboard.PIECES[1-bitboard.turn], bitboard.turn);

        uint64_t captures = attacks & bitboard.PIECES[1-bitboard.turn];
        uint64_t quiet = attacks^captures;
        uint64_t promotion_capture, promotion, to;

        //black pawn
        if(bitboard.turn == 0)
        {
            //promotion captures 
            promotion_capture = captures & KEEP_RANK[0], promotion = quiet & KEEP_RANK[0];
            captures ^= promotion_capture;
            quiet ^= promotion;

            //promtion + capture
            while(promotion_capture){
                to = __builtin_ctzll(promotion_capture);
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_BISHOP));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_QUEEN));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_KNIGHT));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_ROOK));

                promotion_capture ^= (1ULL<<to);
            }


            //promotion only
            while(promotion){
                to = __builtin_ctzll(promotion);
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_BISHOP));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_QUEEN));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_KNIGHT));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_ROOK));

                promotion ^= (1ULL<<to);
            }
            

            //double pawn push
            if(from>>3 == 6){
                uint64_t double_pawn_push_mask = quiet & KEEP_RANK[4];
                quiet &= ~double_pawn_push_mask;

                while(double_pawn_push_mask){
                    moves_list.push_back(encode_move(from, from-16, DOUBLE_PAWN_PUSH));
                    double_pawn_push_mask &= 0;
                }
            }


            //En-Passant capture (this is not part of attacks bitboard)
            if((bitboard.en_passant_square != NO_SQUARE) && (LOOKUP::PAWN_ATTACKS[0][from]&(1ULL<<bitboard.en_passant_square))) // no need to check for empty because en passsant sqaure is naturally empty by definiton
                moves_list.push_back(encode_move(from, (uint8_t) bitboard.en_passant_square, EN_PASSANT));

            
            //quiet pawn push
            while(quiet){
                to = __builtin_ctzll(quiet);
                moves_list.push_back(encode_move(from, to, QUIET_MOVE));
                quiet ^= 1ULL<<to;
            }

            //standard capture
            while(captures){
                to = __builtin_ctzll(captures);
                moves_list.push_back(encode_move(from, to, STANDARD_CAPTURE));
                captures ^= 1ULL<<to;
            }

        }
        //white pawn 
        else
        {
            //promotion captures 
            promotion_capture = captures & KEEP_RANK[7], promotion = quiet & KEEP_RANK[7];  
            captures ^= promotion_capture;
            quiet ^= promotion;

            //promtion +capture
            while(promotion_capture){
                to = __builtin_ctzll(promotion_capture);
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_BISHOP));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_QUEEN));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_KNIGHT));
                moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_ROOK));

                promotion_capture ^= (1ULL<<to);
            }


            //promotion only
            while(promotion){
                to = __builtin_ctzll(promotion);
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_BISHOP));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_QUEEN));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_KNIGHT));
                moves_list.push_back(encode_move(from, to, PROMOTE_TO_ROOK));
                promotion ^= (1ULL<<to);
            }
            
            //double pawn push
            if(from>>3 == 1){
                uint64_t double_pawn_push_mask = quiet & KEEP_RANK[3];
                quiet ^= double_pawn_push_mask;

                while(double_pawn_push_mask){
                    moves_list.push_back(encode_move(from, from+16, DOUBLE_PAWN_PUSH));
                    double_pawn_push_mask &= 0;
                }
            }

            //En-Passant capture (notice en_passant_square is active iff previous pawn was moved 2 steps and current pawn is next to it so en passant sqaure is always empty so no need to check for other pieces there.)
            if(bitboard.en_passant_square != NO_SQUARE && (LOOKUP::PAWN_ATTACKS[1][from]&(1ULL<<bitboard.en_passant_square)))
                moves_list.push_back(encode_move(from, (uint8_t) bitboard.en_passant_square, EN_PASSANT));

            
            //quiet pawn push
            while(quiet){
                to = __builtin_ctzll(quiet);
                moves_list.push_back(encode_move(from, to, QUIET_MOVE));
                quiet ^= (1ULL<<to);
            }

            //standard capture
            while(captures){
                to = __builtin_ctzll(captures);
                moves_list.push_back(encode_move(from, to, STANDARD_CAPTURE));
                captures ^= (1ULL<<to);
            }
        }
        pawns ^= 1ULL<<from ;
    }
}

uint16_t encode_move(uint8_t from, uint8_t to, uint8_t flag){
    return from<<10 | to<<4 | flag;
}

void print_move(uint16_t move){
    std::cout<< static_cast<Square>((move & from_mask)>>10) <<" -> "<< 
                static_cast<Square>((move & to_mask)>>4) << "   "<<
                static_cast<Flag>(move&flag_mask)<<'\n';
}

void GenerateMoves(const BitBoard& bitboard, MoveList& moves_list){
    generate_piecewise_moves<ROOK> (bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<BISHOP> (bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<QUEEN> (bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<KNIGHT> (bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<KING> (bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_pawn_moves(bitboard, moves_list);
    // std::cout << "Generated rook moves : \n";
}