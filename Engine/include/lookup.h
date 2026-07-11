#pragma once
#include <cstdint>
#include "bitboard.h"

namespace LOOKUP{
    extern uint64_t ROOK_MAGIC[64];
    extern uint64_t BISHOP_MAGIC[64];
    extern uint64_t KNIGHT_MOVES[64];
    extern uint64_t PAWN_MOVES[2][64];
    extern uint64_t ROOK_MOVES[64][4096];
    extern uint64_t KING_MOVES[64];
    extern uint64_t BISHOP_MOVES[64][512];
    
    
    uint64_t get_rook_moves(Square square, uint64_t ALL_PIECES);
    uint64_t get_bishop_moves(Square square, uint64_t ALL_PIECES);
    uint64_t get_queen_moves(Square square, uint64_t ALL_PIECES);
    uint64_t get_pawn_moves(Square square, uint64_t FRIENDLY_PIECES, uint64_t ENEMY_PIECES, int turn);
    uint64_t pseudo_legal_moves(uint64_t TABLE_LOOKUP_MOVES, uint64_t FRIENDLY_PIECES);
    void init();
};
