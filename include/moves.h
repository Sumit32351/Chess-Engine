#pragma once
#include <vector>
#include <utility>
#include "board.h"

using namespace std;

extern bool pieceSelected;
extern bool isPromote;
extern int selectedRow;
extern int selectedCol;
extern int promotionRow;
extern int promotionCol;

extern vector<pair<int, int>> validMoves;

void flipTurns();
void generateValidPawnMoves();
void showPromotionMenu();
void generateValidMoves();
bool areOppositeColors(const Piece& a, const Piece& b);