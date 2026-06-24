#pragma once
#include "bitboard.h"
#include <cstdlib>

extern uint64_t perft(int depth, BitBoard& board);
extern void perft_divide(int depth, BitBoard& board);