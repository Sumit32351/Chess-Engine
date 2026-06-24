#pragma once
#include "bitboard.h"

extern void GenerateMoves(const BitBoard& bitboard, MoveList& moves_list);
extern uint16_t encode_move(uint8_t from, uint8_t to, uint8_t flag);
extern void print_move(uint16_t move);