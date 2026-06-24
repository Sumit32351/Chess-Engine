#pragma once
#include "bitboard.h"

extern PieceType board[8][8];
extern BitBoard bitboard;
extern MoveList moves_list;

void initBoard();
void generateBoard();
