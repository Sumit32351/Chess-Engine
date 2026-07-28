#pragma once
#include <cstdlib>
#include <array>
#include <string_view>
#include <cctype>
#include <stack>

#include "masks.h"

enum Color : int {BLACK, WHITE, NO_COLOR};
enum PieceType : int {ROOK, BISHOP, QUEEN, KNIGHT, KING, PAWN, NONE};
enum Flag : int{QUIET_MOVE, DOUBLE_PAWN_PUSH, KING_SIDE_CASTLE, QUEEN_SIDE_CASTLE,  STANDARD_CAPTURE, EN_PASSANT, PROMOTE_TO_KNIGHT, PROMOTE_TO_BISHOP, PROMOTE_TO_ROOK, PROMOTE_TO_QUEEN, CAPTURE_PROMOTE_TO_KNIGHT, CAPTURE_PROMOTE_TO_BISHOP, CAPTURE_PROMOTE_TO_ROOK, CAPTURE_PROMOTE_TO_QUEEN};
enum Square : int {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    NO_SQUARE
};

struct PastBoardState{
    PieceType piece = NONE;
    uint8_t castling_rights;
    Square en_passant_square;
    uint8_t halfmove;
    uint64_t zobrist_key;

    PastBoardState(PieceType to_piece, uint8_t castling_rights, Square en_passant_square, uint8_t halfmove, uint64_t zobrist_key) :
        en_passant_square(en_passant_square), castling_rights(castling_rights),
        piece(to_piece), halfmove(halfmove), zobrist_key(zobrist_key){};

    PastBoardState() = default;
};

struct BitBoard{
private:    
    PastBoardState state_stack[1024];
    uint16_t stack_ptr = 0;
    std::stack<uint16_t> move_history;
    std::vector<uint64_t> state_history;

public:
    uint64_t bitboards[2][6];
    uint64_t PIECES[2];
    uint64_t ALL_PIECES;
    int turn = WHITE; 
    Square en_passant_square = NO_SQUARE;   
    uint8_t castling_rights = 15; // all rights present, lower 2 bits-> black piece right(q side, k side), 2 higher->white (Q side+ K side)
    uint8_t halfmove = 0;
    uint16_t fullmove = 0;
    PieceType board[64];
    Color color[64];
    uint64_t zobrist_key = 0;


/*
    member functions
*/

    void init();

    void print() const;

    bool is_square_attacked(Square square, bool color) const;

    bool MakeMove(uint16_t move);

    void UnMakeMove(uint16_t move);

    void load_fen(std::string_view fen);

    bool isCapture(uint16_t move) const;

    bool kingIncheck() const ;

    uint16_t get_previous_move();

    void push_move(uint16_t move);

    bool is_threefold_repitition() const;

    bool is_insufficient_material() const;
};


class MoveList{
private:
    uint16_t m_moves[256];
    uint8_t m_count{};

public:
    static constexpr int MAX_MOVES = 256;

    MoveList() : m_count(0) {}
   
    void push_back(uint16_t move){
        m_moves[m_count++] = move;
    }

    int size() const {
        return m_count;
    }
    
    void clear(){
        m_count = 0;
    }

    uint16_t operator[](int index) const {
        return m_moves[index];
    }

    uint16_t& operator[](int index) {
        return m_moves[index];
    }

   
    uint16_t* begin() { 
        return &m_moves[0]; 
    }

    uint16_t* end() { 
        return &m_moves[0]+ m_count; 
    }

    const uint16_t* begin() const { 
        return &m_moves[0]; 
    }

    const uint16_t* end() const{ 
        return &m_moves[0]+ m_count; 
    }  

    bool containsMove(uint16_t move) const{
        for(int i=0; i<m_count; ++i){
            if(move == m_moves[i]) return true;
        }

        return false;
    }

    // notice containsMove must be used before this
    uint16_t findMove(uint16_t move) const{
        for(int i=0; i<m_count; ++i){
            if(move == m_moves[i]) return m_moves[i];
        }
        return 0;
    }


    bool containsUnflaggedMove(uint16_t move) const{
        for(int i=0; i<m_count; ++i){
            if(m_moves[i] >> 4 == move >> 4) return true;
        }
        return false;
    }

    // notice containsUnflaggedMove must be used before this
    uint16_t findUnflaggedMove(uint16_t move) const{
        for(int i=0; i<m_count; ++i){
            if(move >> 4 == m_moves[i] >> 4) return m_moves[i];
        }
        return 0;
    }
    
};

const char* const Color_names[] = {"BLACK", "WHITE", "NO_COLOR"};