#pragma once
#include "bitboard.h"
#include <cstdlib>

uint64_t perft(int depth, BitBoard& board);
void perft_divide(int depth, BitBoard& board);