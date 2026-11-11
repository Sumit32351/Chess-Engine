#include <iostream>
#include <algorithm>


#include <masks.h>
#include <zobrist_keys.h>
#include <bitboard.h>
#include <lookup.h>
#include <utils.h>


bool BitBoard::isCapture(uint16_t move) const {
    uint8_t from = (move & from_mask)>>10;
    uint8_t to = (move & to_mask) >> 4;

    return (color[from] == BLACK && color[to] == WHITE)
            || (color[from] == WHITE && color[to] == BLACK)
            || static_cast<Flag>(move & flag_mask) == EN_PASSANT;
};

bool BitBoard::kingIncheck() const{
    return is_square_attacked(static_cast<Square>(__builtin_ctzll(bitboards[turn][KING])), turn);
}

void BitBoard::print() const {
    std::cout << "\n  +-----------------+\n";
    // Ranks go from 7 down to 0 so Rank 8 (black) is printed at the top
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1 << " | "; // Print rank number
        
        for (int file = 0; file < 8; ++file) {
            int square = rank * 8 + file;
            PieceType p = board[square];
            Color c = color[square];

            char symbol = '.'; // Default for NONE
            
            switch(p) {
                case PAWN:   symbol = 'p'; break;
                case KNIGHT: symbol = 'n'; break;
                case BISHOP: symbol = 'b'; break;
                case ROOK:   symbol = 'r'; break;
                case QUEEN:  symbol = 'q'; break;
                case KING:   symbol = 'k'; break;
                default:     symbol = '.'; break;
            }

            // Convert to uppercase if the piece is White
            if (c == WHITE && p != NONE) {
                symbol = std::toupper(symbol);
            }

            std::cout << symbol << " ";
        }
        std::cout << "|\n";
    }
    
    std::cout << "  +-----------------+\n";
    std::cout << "    a b c d e f g h\n\n";
}


// FEN parser 
void BitBoard::load_fen(std::string_view fen) {
    // 1. Wipe the bitboard state completely clean
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 6; ++j) {
            bitboards[i][j] = 0ULL;
        }
        PIECES[i] = 0ULL;
    }

    ALL_PIECES = 0ULL;
    castling_rights = 0;
    en_passant_square = NO_SQUARE;
    stack_ptr = 0;
    zobrist_key = 0ULL;
    halfmove = 0;
    fullmove = 1;

    // The game history belongs to the position being loaded, not the previous one.
    // UCI replays `position ... moves` from the root before every `go`, so without
    // this the repetition history grows without bound and reports false draws.
    move_history = std::stack<uint16_t>{};
    state_history.clear();

    // --- NEW: Wipe the Mailbox arrays ---
    for (int i = 0; i < 64; ++i) {
        board[i] = NONE;
        this->color[i] = NO_COLOR;
    }

    int rank = 7;
    int file = 0;
    size_t i = 0;

    // --- Phase 1: Piece Placement ---
    while (i < fen.length() && fen[i] != ' ') {
        char c = fen[i++];
        
        if (c == '/'){
            rank--;
            file = 0;
        } else if (std::isdigit(c)) {
            file += (c - '0'); 
        } else {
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

            if (piece != NONE) {
                int square = rank * 8 + file;
                
                // Set the piece on the bitboard
                bitboards[color][piece] |= (1ULL << square);
                
                // --- NEW: Set the piece and color on the Mailbox arrays ---
                board[square] = piece;
                this->color[square] = color;
            }
            file++;
        }
    }

    i++; // Skip the space

    // --- Phase 2: Active Color ---
    turn = (fen[i++] == 'w') ? WHITE : BLACK; 
    i++; // Skip the space

    // --- Phase 3: Castling Rights ---
    while (i < fen.length() && fen[i] != ' ') {
        char c = fen[i++];
        switch (c) {
            case 'K': castling_rights |= 8; break; // White Kingside
            case 'Q': castling_rights |= 4; break; // White Queenside
            case 'k': castling_rights |= 2; break; // Black Kingside
            case 'q': castling_rights |= 1; break; // Black Queenside
            case '-': break;
        }
    }
    
    i++; // Skip the space

    // --- Phase 4: En Passant Target Square ---
    if (fen[i] == '-') {
        en_passant_square = NO_SQUARE;
        i++;
    } else {
        int f = fen[i++] - 'a'; // Convert 'a'-'h' to 0-7
        int r = fen[i++] - '1'; // Convert '1'-'8' to 0-7
        en_passant_square = static_cast<Square>(r * 8 + f);
    }

    i++; // Skip space

    // --- Phase 5 & 6: Halfmove clock and fullmove number (optional fields) ---
    int counters[2] = {0, 1};
    for(int field = 0; field < 2 && i < fen.length(); ++field){
        if(!std::isdigit(static_cast<unsigned char>(fen[i])))
            break;

        int value = 0;
        while(i < fen.length() && std::isdigit(static_cast<unsigned char>(fen[i])))
            value = value * 10 + (fen[i++] - '0');

        counters[field] = value;
        i++; // Skip space
    }

    halfmove = static_cast<uint8_t>(std::min(counters[0], 255));
    fullmove = static_cast<uint16_t>(counters[1]);

    // --- Phase 7: Update Occupancy Masks ---
    for (int p = 0; p < 6; ++p) {
        PIECES[WHITE] |= bitboards[WHITE][p];
        PIECES[BLACK] |= bitboards[BLACK][p];
    }
    ALL_PIECES = PIECES[WHITE] | PIECES[BLACK];

    for(int i=0; i<64; ++i){
        if(color[i] != NO_COLOR)
            zobrist_key ^= PIECE_KEY[color[i]][board[i]][i];
    }

    zobrist_key ^= CASTLING_RIGHT_KEY[castling_rights];
    if(en_passant_square != NO_SQUARE)
        zobrist_key ^= EN_PASSANT_KEY[en_passant_square%8];
    if(turn == BLACK)
        zobrist_key ^= SIDE_KEY;

    // The loaded position is the first entry of the new repetition history.
    state_history.push_back(zobrist_key);
}


/*
    This function answers the question - is a piece of Color as color standing on position sqaure is in 
    immediate danger of being captured?

    Arguments - sqaure on which piece standing, color of piece assumed

    Unoptimized
*/

void BitBoard::init(){
    load_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

bool BitBoard::is_square_attacked(Square square, bool color) const {
    uint64_t knight_attack = LOOKUP::KNIGHT_MOVES[square] & bitboards[1-color][KNIGHT];
    uint64_t rook_attack = LOOKUP::get_rook_moves(square, ALL_PIECES) & (bitboards[1-color][ROOK] | bitboards[1-color][QUEEN]);
    uint64_t bishop_attack = LOOKUP::get_bishop_moves(square, ALL_PIECES) & (bitboards[1-color][BISHOP] | bitboards[1-color][QUEEN]);
    uint64_t pawn_attack = LOOKUP::PAWN_MOVES[color][square] & bitboards[1-color][PAWN];    
    uint64_t king_attack = LOOKUP::KING_MOVES[square] & bitboards[1-color][KING];
    return (knight_attack | rook_attack | bishop_attack | pawn_attack | king_attack) ;
}


/*
    Check the representation for board is also updated whenever some vitboard are updated
*/

bool BitBoard::MakeMove(uint16_t move){

    uint8_t from = (move & from_mask)>>10 , to = (move & to_mask)>>4;
    Flag flag = static_cast<Flag> (move & flag_mask);

    //Find concerned pieces directly from board representation
    PieceType to_piece = board[to], from_piece = board[from];

    // Snapshot state (zobrist_key included) BEFORE any mutation, for UnMakeMove
    state_stack[stack_ptr] = PastBoardState(to_piece, castling_rights, en_passant_square, halfmove, zobrist_key);
    stack_ptr++;
    halfmove++;

    // XOR out the old castling rights/en-passant square as they may change below
    zobrist_key ^= CASTLING_RIGHT_KEY[castling_rights];
    if(en_passant_square != NO_SQUARE)
        zobrist_key ^= EN_PASSANT_KEY[en_passant_square%8];

    //Erase piece from piece in current position(never empty so always erasable)
    bitboards[turn][from_piece] ^= 1ULL<<from;

    //empty the from position
    zobrist_key ^= PIECE_KEY[color[from]][board[from]][from];
    board[from] = NONE;
    color[from] = NO_COLOR;

    if(from_piece == PAWN || to_piece != NONE)
        halfmove = 0;

    //Erase target sqaure if occupied
    if(to_piece != NONE){
        bitboards[1-turn][to_piece] ^= 1ULL<<to;
        zobrist_key ^= PIECE_KEY[1-turn][to_piece][to];
    }


    //strip away castling rights if captured piece is rook
    if(to_piece == ROOK){
        if(to == 56) castling_rights &= ~(1);   // a8: black queenside
        else if(to == 63) castling_rights &= ~(2);   // h8: black kingside
        else if(to == 0)  castling_rights &= ~(4);   // a1: white queenside
        else if(to == 7)  castling_rights &= ~(8);   // h1: white kingside
    }

    //Update castling rights
    if(from_piece == KING)
        castling_rights &= ~(3<<(turn<<1));

    else if(from_piece == ROOK){

        if(from == 56) castling_rights &= ~(1);   // a8: black queenside
        else if(from == 63) castling_rights &= ~(2);   // h8: black kingside
        else if(from == 0)  castling_rights &= ~(4);   // a1: white queenside
        else if(from == 7)  castling_rights &= ~(8);   // h1: white kingside

    }

    // reupdate en passant sqaure  as moveGeneration has already be completed before makeMove
    en_passant_square = NO_SQUARE;

    switch (flag){

        case QUIET_MOVE:
            break;

        case DOUBLE_PAWN_PUSH:
            if(turn == 0) en_passant_square = static_cast<Square>(to+8);
            else en_passant_square = static_cast<Square> (to-8);
            break;

        case KING_SIDE_CASTLE:
            bitboards[turn][ROOK] ^= 1ULL<<(to+1);
            bitboards[turn][ROOK] ^= 1ULL<<(to-1);
            zobrist_key ^= PIECE_KEY[turn][ROOK][to+1];
            zobrist_key ^= PIECE_KEY[turn][ROOK][to-1];
            board[to+1] = NONE; color[to+1] = NO_COLOR;
            board[to-1] = ROOK; color[to-1] = static_cast<Color>(turn);
            break;

        case QUEEN_SIDE_CASTLE:
            bitboards[turn][ROOK] ^= 1ULL<<(to-2);
            bitboards[turn][ROOK] ^= 1ULL<<(to+1);
            zobrist_key ^= PIECE_KEY[turn][ROOK][to-2];
            zobrist_key ^= PIECE_KEY[turn][ROOK][to+1];
            board[to-2] = NONE; color[to-2] = NO_COLOR;
            board[to+1] = ROOK; color[to+1] = static_cast<Color>(turn);
            break;

        case STANDARD_CAPTURE:
            break;

        case EN_PASSANT :
            if(turn == 0) { // Black capturing White
                bitboards[1-turn][PAWN] ^= 1ULL<<(to+8);
                zobrist_key ^= PIECE_KEY[1-turn][PAWN][to+8];
                board[to+8] = NONE;         // Clear the actual captured pawn
                color[to+8] = NO_COLOR;
            } else {
                bitboards[1-turn][PAWN] ^= 1ULL<<(to-8);
                zobrist_key ^= PIECE_KEY[1-turn][PAWN][to-8];
                board[to-8] = NONE;
                color[to-8] = NO_COLOR;
            }
            break;

        case PROMOTE_TO_KNIGHT:
            from_piece = KNIGHT ;
            break ;

        case PROMOTE_TO_BISHOP:
            from_piece = BISHOP ;
            break ;

        case PROMOTE_TO_ROOK:
            from_piece = ROOK;
            break;

        case PROMOTE_TO_QUEEN:
            from_piece = QUEEN;
            break;

        case CAPTURE_PROMOTE_TO_BISHOP:
            from_piece = BISHOP;
            break;

        case CAPTURE_PROMOTE_TO_KNIGHT:
            from_piece = KNIGHT;
            break;

        case CAPTURE_PROMOTE_TO_ROOK:
            from_piece = ROOK;
            break;

        default:
            from_piece = QUEEN;
            break;
    }

    bitboards[turn][from_piece] ^= 1ULL<<to;
    zobrist_key ^= PIECE_KEY[turn][from_piece][to];
    board[to] = from_piece;
    color[to] = static_cast<Color>(turn);

    // XOR in the new castling rights / en-passant square
    zobrist_key ^= CASTLING_RIGHT_KEY[castling_rights];
    if(en_passant_square != NO_SQUARE)
        zobrist_key ^= EN_PASSANT_KEY[en_passant_square%8];

    // side to move always flips
    zobrist_key ^= SIDE_KEY;

    PIECES[0] &= 0;
    PIECES[1] &= 0;
    for(int i=0; i<6; ++i){
        PIECES[0] |= bitboards[0][i];
        PIECES[1] |= bitboards[1][i];
    }

    ALL_PIECES = PIECES[0] | PIECES[1];
    fullmove += (1^turn);
    turn ^= 1;

    if(is_square_attacked(static_cast<Square> (__builtin_ctzll(bitboards[turn^1][KING])), turn^1)){
        UnMakeMove(move);
        return false;
    }

    return true;
}


void BitBoard::UnMakeMove(uint16_t move){
    uint16_t from = (move & from_mask)>>10, to = (move & to_mask)>>4;
    Flag flag = static_cast<Flag> (move & flag_mask);
    
    stack_ptr--;
    PastBoardState pastState(state_stack[stack_ptr]);
    zobrist_key = pastState.zobrist_key;
    turn ^= 1;   // the turn during makeMove
    
    // to_piece->captured piece, from_piece -> final piece after moving
    PieceType to_piece = pastState.piece, from_piece = board[to];
    

    //Empty the square we moved the piece to
    bitboards[turn][from_piece] ^= 1ULL<<to;

    //restore captured/empty sqaure we controlled
    board[to] = to_piece;
    if(to_piece != NONE){
        color[to] = static_cast<Color>(1-turn);
        bitboards[1-turn][to_piece] ^= 1ULL<<to;
    }else 
        color[to] = NO_COLOR;

    
    //halfmove 
    halfmove = pastState.halfmove;
    //fullmove
    fullmove -= 1^turn;

    en_passant_square = pastState.en_passant_square;

    switch (flag){
        case DOUBLE_PAWN_PUSH:
        
        case QUIET_MOVE:
            break;

        case KING_SIDE_CASTLE:
            if(turn == 0){
                bitboards[turn][ROOK] ^= 1ULL<<61;
                bitboards[turn][ROOK] ^= 1ULL<<63;
                board[63] = ROOK;
                color[63] = BLACK;
                board[61] = NONE;
                color[61] = NO_COLOR;
            }else{
                bitboards[turn][ROOK] ^= 1ULL<<5;
                bitboards[turn][ROOK] ^= 1ULL<<7;
                board[7] = ROOK;
                color[7] = WHITE;
                board[5] = NONE;
                color[5] = NO_COLOR;
            }

            break;

        case QUEEN_SIDE_CASTLE:
            if(turn == 0){
                bitboards[turn][ROOK] ^= (1ULL<<59);
                bitboards[turn][ROOK] ^= 1ULL<<56;
                board[56] = ROOK; 
                color[56] = BLACK;
                board[59] = NONE; 
                color[59] = NO_COLOR;
            }else{
                bitboards[turn][ROOK] ^= (1ULL<<3);
                bitboards[turn][ROOK] ^= 1ULL;
                board[0] = ROOK;  
                color[0] = WHITE;
                board[3] = NONE;  
                color[3] = NO_COLOR;
            }
            break;

        case STANDARD_CAPTURE:
            break;

        case EN_PASSANT:
            if(turn == 0){
                bitboards[1^turn][PAWN] |= 1ULL<<(to+8);
                board[to+8] = PAWN;
                color[to+8] = static_cast<Color>(1^turn);
            } else{
                bitboards[1^turn][PAWN] |= 1ULL<<(to-8);
                board[to-8] = PAWN;
                color[to-8] = static_cast<Color>(1^turn);
            }
            break;

        case PROMOTE_TO_KNIGHT:

        case PROMOTE_TO_BISHOP:

        case PROMOTE_TO_ROOK:

        case PROMOTE_TO_QUEEN:
    
        case CAPTURE_PROMOTE_TO_BISHOP:
            
        case CAPTURE_PROMOTE_TO_KNIGHT:
            
        case CAPTURE_PROMOTE_TO_ROOK:

        case CAPTURE_PROMOTE_TO_QUEEN:

        default:
            from_piece = PAWN;
    }
    
    bitboards[turn][from_piece] |= (1ULL<<from);
    board[from] = from_piece;
    color[from] = static_cast<Color>(turn);

    castling_rights = pastState.castling_rights;

    PIECES[0] &= 0;
    PIECES[1] &= 0;
    for(int i=0; i<6; ++i){
        PIECES[0] |= bitboards[0][i];
        PIECES[1] |= bitboards[1][i];
    }

    ALL_PIECES = PIECES[0] | PIECES[1];
}

uint16_t BitBoard::get_previous_move(){
    return move_history.top();
}

void BitBoard::push_move(uint16_t move){
    move_history.push(move);
    state_history.push_back(zobrist_key);
}

bool BitBoard::is_threefold_repitition() const{

    size_t N = state_history.size();
    if(N < 2)
        return false;

    int cnt = 1;

    for(int i=0; i<N-1; ++i){
        if(state_history[i] == state_history.back())
            cnt++;
    }

    if(cnt > 2)
        return true;

    return false;
}

bool BitBoard::is_insufficient_material() const{

    // A pawn, rook, or queen on either side can always force a check-mate.
    if(bitboards[WHITE][PAWN] || bitboards[BLACK][PAWN] || bitboards[WHITE][ROOK] || bitboards[BLACK][ROOK] ||
       bitboards[WHITE][QUEEN] || bitboards[BLACK][QUEEN])
        return false;

    int whiteBishops = __builtin_popcountll(bitboards[WHITE][BISHOP]);
    int blackBishops = __builtin_popcountll(bitboards[BLACK][BISHOP]);
    int whiteKnights = __builtin_popcountll(bitboards[WHITE][KNIGHT]);
    int blackKnights = __builtin_popcountll(bitboards[BLACK][KNIGHT]);

    int whiteMinors = whiteBishops + whiteKnights;
    int blackMinors = blackBishops + blackKnights;

    // King vs king
    if(whiteMinors == 0 && blackMinors == 0)
        return true;

    // King + lone minor vs king
    if((whiteMinors == 1 && blackMinors == 0) || (whiteMinors == 0 && blackMinors == 1))
        return true;

    // King + bishop vs king + bishop, bishops on the same color sqaure
    if(whiteBishops == 1 && blackBishops == 1 && whiteKnights == 0 && blackKnights == 0){
        int whiteSquare = __builtin_ctzll(bitboards[WHITE][BISHOP]);
        int blackSquare = __builtin_ctzll(bitboards[BLACK][BISHOP]);
        bool sameSquareColor = ((whiteSquare/8 + whiteSquare%8) & 1) == ((blackSquare/8 + blackSquare%8) & 1);
        return sameSquareColor;
    }

    return false;
}