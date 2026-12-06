#pragma once
#include <cstdint>
#include <bitboard.h>

//Forawrd Declaration
class MoveList;

void GenerateMoves(const BitBoard& bitboard, MoveList& moves_list);
void generateMovesForSquare(const BitBoard& B, MoveList& moves_list, Square square);
uint16_t encode_move(uint8_t from, uint8_t to, uint8_t flag);
void print_move(uint16_t move);
void generateCaptures(const BitBoard& B, MoveList& moves_list);