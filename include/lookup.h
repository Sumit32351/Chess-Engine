#include <cstdint>

namespace LOOKUP{
    extern uint64_t KNIGHT_ATTACKS[64];
    extern uint64_t PAWN_ATTACKS[2][64];
    extern uint64_t ROOK_ATTACKS[64][4096];
    extern uint64_t KING_ATTACKS[64];

    
    extern uint64_t generate_rook_attack(uint8_t piece, uint64_t ALL_PIECES);
    extern uint64_t generate_bishop_attack(uint8_t piece, uint64_t ALL_PIECES);
    extern uint64_t generate_queen_attack(uint8_t piece, uint64_t ALL_PIECES);
    extern uint64_t pawn_pseudo_legal_moves(uint8_t piece, uint64_t FRIENDLY_PIECES, uint64_t ENEMY_PIECES, bool turn);
    extern uint64_t pseudo_legal_attack(uint64_t TABLE_LOOKUP_ATTACK, uint64_t FRIENDLY_PIECES);
    extern uint64_t ROOK_MAGIC[64];
    extern uint64_t BISHOP_MAGIC[64];
    extern void init();
};
