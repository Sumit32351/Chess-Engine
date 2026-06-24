#include <stack>
#include "bitboard.h"
#include "lookup.h"
#include "utils.h"
#include "masks.h"
#include <string_view>
#include <cctype>


// FEN parser 

void BitBoard::load_fen(std::string_view fen) {
    // 1. Wipe the board state completely clean
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 6; ++j) {
            bitboards[i][j] = 0ULL;
        }
        PIECES[i] = 0ULL;
    }

    ALL_PIECES = 0ULL;
    castling_rights = 0;
    en_passant_square = NO_SQUARE; // Assuming 64 represents NO_SQUARE
    stack_ptr = 0;        // Reset the history stack

    int rank = 7;
    int file = 0;
    size_t i = 0;

    //Psrt 1: Piece Placement
    while (i < fen.length() && fen[i] != ' '){
        char c = fen[i++];
        
        if (c == '/'){
            rank--;
            file = 0;
        }else if (std::isdigit(c)){
            file += (c - '0'); 
        }else{
            Color color = std::islower(c) ? BLACK : WHITE; 
            PieceType piece = NONE;
            char type = std::tolower(c);

            switch (type) {
                case 'p': piece = PAWN; break;
                case 'n': piece = KNIGHT; break;
                case 'b': piece = BISHOP; break;
                case 'r': piece = ROOK; break;
                case 'q': piece = QUEEN; break;
                case 'k': piece = KING; break;
            }

            if (piece != NONE){
                int square = rank * 8 + file;
                bitboards[color][piece] |= (1ULL << square);
            }
            file++;
        }
    }

    i++; // Skip the space

    // Phase 2: Active Color 
    // Update to match your Color enum
    turn = (fen[i++] == 'w') ? WHITE : BLACK;
    i++; // Skip the space

    //Phase 3: Castling Rights
    while (i < fen.length() && fen[i] != ' ') {
        char c = fen[i++];
        switch (c) {
            case 'K': castling_rights |= 1; break; // White Kingside  (bit 0)
            case 'Q': castling_rights |= 2; break; // White Queenside (bit 1)
            case 'k': castling_rights |= 4; break; // Black Kingside  (bit 2)
            case 'q': castling_rights |= 8; break; // Black Queenside (bit 3)
            case '-': break;
        }
    }
    
    i++; // Skip the space

    //Phase 4: En Passant Target Square
    if (fen[i] == '-') {
        en_passant_square = NO_SQUARE;
        i++;
    } else {
        int f = fen[i++] - 'a'; // Convert 'a'-'h' to 0-7
        int r = fen[i++] - '1'; // Convert '1'-'8' to 0-7
        en_passant_square = static_cast<Square>(r*8 + f);
    }

    //Phase 5 & 6: Halfmove and Fullmove
    i++; // Skip space
    
    int halfmove = 0;
    while (i < fen.length() && fen[i] != ' ') {
        halfmove = halfmove * 10 + (fen[i++] - '0');
    }

    // board.fifty_move_counter = halfmove; 
    
    i++; // Skip space

    int fullmove = 0;
    while (i < fen.length() && fen[i] != ' ') {
        fullmove = fullmove * 10 + (fen[i++] - '0');
    }

    //Phase 7: Update Occupancy Masks
    for (int p = 0; p < 6; ++p) {
        PIECES[0] |= bitboards[0][p];
        PIECES[1] |= bitboards[1][p];
    }
    ALL_PIECES = PIECES[0] | PIECES[1];
}



/*
    This function answers the question - is a piece of Color as color standing on position sqaure is in 
    immediate danger of being captured?

    Arguments - sqaure on which piece standing, color of piece assumed

    Unoptimized
*/

bool BitBoard::is_square_attacked(Square square, bool color) const {
    uint64_t knight_attack = LOOKUP::KNIGHT_ATTACKS[square] & bitboards[1-color][KNIGHT];
    uint64_t rook_attack = LOOKUP::generate_rook_attack(square, ALL_PIECES) & (bitboards[1-color][ROOK] | bitboards[1-color][QUEEN]);
    uint64_t bishop_attack = LOOKUP::generate_bishop_attack(square, ALL_PIECES) & (bitboards[1-color][BISHOP] | bitboards[1-color][QUEEN]);
    uint64_t pawn_attack = LOOKUP::pawn_pseudo_legal_attack(square, PIECES[1-color], PIECES[color], 1-color) & bitboards[1-color][PAWN];

    return (knight_attack | rook_attack | bishop_attack | pawn_attack) ;
}




bool BitBoard::MakeMove(uint16_t move){

    uint16_t from = move & from_mask, to = to_mask&move;
    Flag flag = static_cast<Flag> (move & flag_mask);
    
    stack_ptr++;
    
    // This can be further optimized
    // To piece set to sentinel value initially
    PieceType to_piece = NONE, from_piece;
    for(int i=0; i<6; ++i)
        if(bitboards[turn][i]&(1ULL<<from)) from_piece = static_cast<PieceType>(i);
    
    for(int i=0; i<6; ++i)
        if(bitboards[1-turn][i]&(1ULL<<to)) to_piece = static_cast<PieceType>(i);

    
    state_stack[stack_ptr] = PastBoardState(to_piece, castling_rights, en_passant_square);
    stack_ptr++;

    bitboards[turn][from_piece] ^= 1ULL<<from;


    //Update castling rights
    if(from_piece == KING) castling_rights &= ~(3<<(turn<<1));

    if(from_piece == ROOK){
        if(from%8 == 0) castling_rights &= ~(1<<(turn<<1));
        else castling_rights &= ~(2<<(turn<<1));
    }


    switch (flag){

        case QUIET_MOVE:
            bitboards[turn][from_piece] ^= 1ULL<<to;
            break;

        case DOUBLE_PAWN_PUSH:
            bitboards[turn][from_piece] ^= 1ULL<<to;
            if(turn == 0) en_passant_square = static_cast<Square>(to+8);
            else en_passant_square = static_cast<Square> (to-8);
            break;

        case KING_SIDE_CASTLE:
            bitboards[turn][KING] ^= 1ULL<<to;
            bitboards[turn][ROOK] ^= 1ULL<<(to+1);
            bitboards[turn][ROOK] ^= 1ULL<<(to-1);
            castling_rights ^= 3 << (2*turn);
            break;

        case QUEEN_SIDE_CASTLE:
            bitboards[turn][KING] ^= 1ULL<<to;
            bitboards[turn][ROOK] ^= 1ULL<<(to+1);
            bitboards[turn][ROOK] ^= 1ULL<<(to-2);
            castling_rights ^= 3 << (2*turn);
            break;

        case STANDARD_CAPTURE:
            bitboards[turn][from_piece] ^= 1ULL<<to;
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            break;

        case EN_PASSANT:
            bitboards[turn][PAWN] ^= 1ULL<<to;
            if(turn == 0) bitboards[1-turn][PAWN] ^= 1ULL<<(to-8);
            else bitboards[1-turn][PAWN] ^= 1ULL<<(to+8);
            en_passant_square = NO_SQUARE;

            break;

        case PROMOTE_TO_KNIGHT:
            bitboards[turn][KNIGHT] ^= 1ULL<<to;
            break;

        case PROMOTE_TO_BISHOP:
            bitboards[turn][BISHOP] ^= 1ULL<<to;
            break;

        case PROMOTE_TO_ROOK:
            bitboards[turn][ROOK] ^= 1ULL<<to;
            break;

        case PROMOTE_TO_QUEEN:
            bitboards[turn][QUEEN] ^= 1ULL<<to;
            break;

        case CAPTURE_PROMOTE_TO_BISHOP:
            bitboards[turn][BISHOP] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            break;

        case CAPTURE_PROMOTE_TO_KNIGHT:
            bitboards[turn][KNIGHT] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            break;

        case CAPTURE_PROMOTE_TO_ROOK:
            bitboards[turn][ROOK] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            break;

        default:
            bitboards[turn][QUEEN] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
    }
    
    if(is_square_attacked(static_cast<Square> (bitboards[turn][KING]), turn)){
        UnMakeMove(move);
        return false;
    }
    
    turn ^= true;
    return true;
}




void BitBoard::UnMakeMove(uint16_t move){
    uint16_t from = (move & from_mask)>>10, to = (move & to_mask)>>4;
    Flag flag = static_cast<Flag> (move & flag_mask);
    
    stack_ptr--;
    PastBoardState pastState(state_stack[stack_ptr]);
    turn ^= 1;
    // This can be further optimized
    // To piece set to sentinel value initially
    PieceType to_piece = pastState.piece, from_piece;
    
    switch (flag){

        case QUIET_MOVE :
            from_piece = to_piece;
            bitboards[turn][to_piece] ^= (1ULL<<to); 
            break;

        case DOUBLE_PAWN_PUSH:
            from_piece = to_piece;
            bitboards[turn][from_piece] ^= 1ULL<<to;
            en_passant_square = NO_SQUARE;
            break;

        case KING_SIDE_CASTLE:
            from_piece = to_piece;
            
            if(turn == 0){
                bitboards[turn][ROOK] ^= 1ULL<<61;
                bitboards[turn][ROOK] ^= 1ULL<<63;
            }else{
                bitboards[turn][ROOK] ^= 1ULL<<5;
                bitboards[turn][ROOK] ^= 1ULL<<7;
            }
            break;

        case QUEEN_SIDE_CASTLE:
            from_piece = to_piece;
                
            if(turn == 0){
                bitboards[turn][ROOK] ^= (1ULL<<59);
                bitboards[turn][ROOK] ^= 1ULL<<56;
            }else{
                bitboards[turn][ROOK] ^= (1ULL<<3);
                bitboards[turn][ROOK] ^= 1ULL;
            }
            break;

        case STANDARD_CAPTURE:
            for(int i=0; i<6; ++i)
                if(bitboards[turn][i]&(1ULL<<to)) from_piece = static_cast<PieceType>(i);
            bitboards[turn][from_piece] ^= 1ULL<<to;
            break;

        case EN_PASSANT:
            bitboards[turn][PAWN] ^= 1ULL<<to;
            if(turn == 0)
                bitboards[1^turn][PAWN] ^= 1ULL<<(to+8);
            else
                bitboards[1^turn][PAWN] ^= 1ULL<<(to-8);
        
            break;

        case PROMOTE_TO_KNIGHT:
            bitboards[turn][KNIGHT] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        case PROMOTE_TO_BISHOP:
            bitboards[turn][BISHOP] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        case PROMOTE_TO_ROOK:
            bitboards[turn][ROOK] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        case PROMOTE_TO_QUEEN:
            bitboards[turn][QUEEN] ^= 1ULL<<to;
            from_piece = PAWN;
            break;
        
        case CAPTURE_PROMOTE_TO_BISHOP:
            bitboards[turn][BISHOP] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        case CAPTURE_PROMOTE_TO_KNIGHT:
            bitboards[turn][KNIGHT] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        case CAPTURE_PROMOTE_TO_ROOK:
            bitboards[turn][ROOK] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            from_piece = PAWN;
            break;

        default:
            bitboards[turn][QUEEN] ^= 1ULL<<to; 
            bitboards[1-turn][to_piece] ^= 1ULL<<to;
            from_piece = PAWN;
    }
    
    bitboards[turn][from_piece] ^= (1ULL<<from);
    castling_rights = pastState.castling_rights;
}