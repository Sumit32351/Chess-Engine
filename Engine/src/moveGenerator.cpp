#include <iostream>
#include <vector>


#include <masks.h>
#include <lookup.h>
#include <moveGenerator.h>
#include <movelist.h>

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
// use less branch instruction as they waste cpu cycles.


void generate_king_moves(const BitBoard& B, MoveList& moves_list){
    Square square = static_cast<Square>(__builtin_ctzll(B.bitboards[B.turn][KING]));
    uint64_t friendly_pieces = B.PIECES[B.turn];
    uint64_t enemy_pieces = B.PIECES[1-B.turn];

    uint64_t attacks = LOOKUP::pseudo_legal_moves(LOOKUP::KING_MOVES[square], friendly_pieces);

    uint64_t capture_squares = attacks & enemy_pieces, empty_squares = attacks ^ capture_squares;
    while(capture_squares){
        uint8_t to = __builtin_ctzll(capture_squares);
        moves_list.push_back(encode_move(square, to, STANDARD_CAPTURE));
        capture_squares ^= 1ULL<<to;
    }

    while(empty_squares){
        uint8_t to = __builtin_ctzll(empty_squares);
        moves_list.push_back(encode_move(square, to, QUIET_MOVE));
        empty_squares ^= 1ULL<<to;
    }

    // castling is not included in king attacks so we dont need to xor it with exsiting movable squares.
    if(B.turn == 0)
    {
        if((B.castling_rights&(1ULL)) && !(B.ALL_PIECES & (QUEEN_SIDE_CASTLE_NOT_POSSIBLE<<56)) && 
            !B.is_square_attacked(E8,0)  &&  !B.is_square_attacked(D8, 0)  && 
            !B.is_square_attacked(C8,0)   
        )

            moves_list.push_back(encode_move(60, 58, QUEEN_SIDE_CASTLE));
        

        if( (B.castling_rights&2ULL) && !(B.ALL_PIECES & (KING_SIDE_CASTLE_NOT_POSSIBLE<<56)) && 
            !B.is_square_attacked(E8,0)  &&  !B.is_square_attacked(F8, 0)  && 
            !B.is_square_attacked(G8,0)    
        )

            moves_list.push_back(encode_move(60, 62, KING_SIDE_CASTLE));
        
    }
    else
    {
        if((B.castling_rights&(4ULL)) && !(B.ALL_PIECES & QUEEN_SIDE_CASTLE_NOT_POSSIBLE) &&
            !B.is_square_attacked(E1,1)  &&  !B.is_square_attacked(D1,1)  && 
            !B.is_square_attacked(C1,1)
        )
            moves_list.push_back(encode_move(4, 2, QUEEN_SIDE_CASTLE));


        if((B.castling_rights&(8ULL)) && !(B.ALL_PIECES & KING_SIDE_CASTLE_NOT_POSSIBLE) && 
            !B.is_square_attacked(E1,1)  &&  !B.is_square_attacked(F1, 1)  && 
            !B.is_square_attacked(G1,1) 
        )
            moves_list.push_back(encode_move(4, 6, KING_SIDE_CASTLE));
        
    }
}

template <int PieceType>
void generate_piecewise_moves(const BitBoard& B, MoveList& moves_list){
    uint64_t pieces = B.bitboards[B.turn][PieceType];
    uint64_t friendly_pieces = B.PIECES[B.turn];
    uint64_t enemy_pieces = B.PIECES[1-B.turn];
   
    while(pieces){
        Square from = static_cast<Square>(__builtin_ctzll(pieces));
        uint64_t attacks = 0;

        if constexpr (PieceType == ROOK)
            attacks = LOOKUP::pseudo_legal_moves(LOOKUP::get_rook_moves(from, B.ALL_PIECES), friendly_pieces);

        else if constexpr(PieceType == BISHOP)
            attacks = LOOKUP::pseudo_legal_moves(LOOKUP::get_bishop_moves(from, B.ALL_PIECES), friendly_pieces);

        else if constexpr (PieceType == QUEEN)
            attacks =  LOOKUP::pseudo_legal_moves(LOOKUP::get_bishop_moves(from, B.ALL_PIECES), friendly_pieces)|
            LOOKUP::pseudo_legal_moves(LOOKUP::get_rook_moves(from, B.ALL_PIECES), friendly_pieces);

        else if constexpr (PieceType == KNIGHT)
            attacks = LOOKUP::pseudo_legal_moves(LOOKUP::KNIGHT_MOVES[from], friendly_pieces);

        else 
            generate_king_moves(B, moves_list);
            
        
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

void generate_pawn_moves(const BitBoard& B, MoveList& moves_list, Square from){
    uint64_t attacks = LOOKUP::get_pawn_moves(from, B.PIECES[B.turn], B.PIECES[1-B.turn], B.turn);
    uint64_t captures = attacks & B.PIECES[1-B.turn];
    uint64_t quiet = attacks^captures;
    uint64_t promotion_capture, promotion, to;

    //black pawn
    if(B.turn == 0)
    {
        //promotion captures 
        promotion_capture = captures & KEEP_RANK[0], promotion = quiet & KEEP_RANK[0];
        captures ^= promotion_capture;
        quiet ^= promotion;

        //promtion + capture
        while(promotion_capture){
            to = __builtin_ctzll(promotion_capture);
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_QUEEN));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_BISHOP));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_KNIGHT));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_ROOK));
            promotion_capture ^= (1ULL<<to);
        }


        //promotion only
        while(promotion){
            to = __builtin_ctzll(promotion);
            moves_list.push_back(encode_move(from, to, PROMOTE_TO_QUEEN));
            moves_list.push_back(encode_move(from, to, PROMOTE_TO_BISHOP));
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
        if((B.en_passant_square != NO_SQUARE) && (LOOKUP::PAWN_MOVES[0][from]&(1ULL<<B.en_passant_square))) // no need to check for empty because en passsant sqaure is naturally empty by definiton
            moves_list.push_back(encode_move(from, (uint8_t) B.en_passant_square, EN_PASSANT));

        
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
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_QUEEN));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_BISHOP));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_KNIGHT));
            moves_list.push_back(encode_move(from, to, CAPTURE_PROMOTE_TO_ROOK));

            promotion_capture ^= (1ULL<<to);
        }


        //promotion only
        while(promotion){
            to = __builtin_ctzll(promotion);
            moves_list.push_back(encode_move(from, to, PROMOTE_TO_QUEEN));
            moves_list.push_back(encode_move(from, to, PROMOTE_TO_BISHOP));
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
        if(B.en_passant_square != NO_SQUARE && (LOOKUP::PAWN_MOVES[1][from]&(1ULL<<B.en_passant_square)))
            moves_list.push_back(encode_move(from, (uint8_t) B.en_passant_square, EN_PASSANT));

        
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
}

void generate_all_pawn_moves(const BitBoard& B, MoveList& moves_list){
    uint64_t pawns = B.bitboards[B.turn][PAWN];
    Square from;

    while(pawns){
        generate_pawn_moves(B, moves_list, static_cast<Square>(__builtin_ctzll(pawns)));
        pawns &= pawns-1;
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

void GenerateMoves(const BitBoard& B, MoveList& moves_list){
    generate_piecewise_moves<ROOK> (B, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<BISHOP> (B, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<QUEEN> (B, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<KNIGHT> (B, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_piecewise_moves<KING> (B, moves_list);
    // std::cout << "Generated rook moves : \n";
    generate_all_pawn_moves(B, moves_list);
    // std::cout << "Generated rook moves : \n";
}


void generateMovesForSquare(const BitBoard& B, MoveList& moves_list, Square square){
    PieceType piece = B.board[square];

    uint64_t attacks = 0, friendly_pieces = B.PIECES[B.turn], enemy_pieces = B.PIECES[1-B.turn];

    if(piece == ROOK)
        attacks = LOOKUP::pseudo_legal_moves(LOOKUP::get_rook_moves(square, B.ALL_PIECES) , friendly_pieces);

    else if(piece == BISHOP)
        attacks = LOOKUP::pseudo_legal_moves(LOOKUP::get_bishop_moves(square, B.ALL_PIECES), friendly_pieces);

    else if(piece == QUEEN)
        attacks = LOOKUP::pseudo_legal_moves(LOOKUP::get_bishop_moves(square, B.ALL_PIECES) |
                LOOKUP::get_rook_moves(square, B.ALL_PIECES), friendly_pieces);

    else if(piece == KNIGHT)
        attacks =  LOOKUP::pseudo_legal_moves(LOOKUP::KNIGHT_MOVES[square], friendly_pieces);

    else if(piece == KING)
        generate_king_moves(B, moves_list);

    else
        generate_pawn_moves(B, moves_list, square);



    uint64_t capture_squares = attacks & enemy_pieces, empty_squares = attacks ^ capture_squares;
    while(capture_squares){
        uint8_t to = __builtin_ctzll(capture_squares);
        moves_list.push_back(encode_move(square, to, STANDARD_CAPTURE));
        capture_squares ^= 1ULL<<to;
    }

    while(empty_squares){
        uint8_t to = __builtin_ctzll(empty_squares);
        moves_list.push_back(encode_move(square, to, QUIET_MOVE));
        empty_squares ^= 1ULL<<to;
    }

}

void generateCaptures(const BitBoard& B, MoveList& moves_list){
    MoveList moves;
    GenerateMoves(B, moves);

    for(int i=0; i<moves.size(); ++i){
        if((B.color[moves[i] >> 10] == B.turn && B.color[(moves[i]&to_mask)>>4] == 1-B.turn)  ||  static_cast<Flag> (moves[i] & flag_mask) == EN_PASSANT)
            moves_list.push_back(moves[i]);
    }
}
