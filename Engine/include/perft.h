#pragma once
#include <cstdlib>

#include <bitboard.h>


uint64_t perft(int depth, BitBoard& board);
void perft_divide(int depth, BitBoard& board);