#pragma once
#include <vector>
#include <utility>
#include "board.h"

using namespace std;

extern bool pieceSelected;
extern int selectedRow;
extern int selectedCol;
extern bool isPromote;
extern int promotionRow;
extern int promotionCol;
extern vector<bool> bCastle;
extern vector<bool> wCastle; 
extern vector<pair<int, int>> validMoves;
extern Piece board[8][8];
extern Color turn;
extern vector<int> bPawn;
extern vector<int> wPawn;
extern bool enPassant;
extern int enPassantRow;
extern int enPassantCol;
extern int bCol;
extern int bRow;

