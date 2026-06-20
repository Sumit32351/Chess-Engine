#pragma once

#include <map>
#include <vector>
#include <utility>
#include "board.h"

using namespace std;

// Board constants
const int WINDOW_WIDTH = 640;
const int WINDOW_HEIGHT = 640;
const int BOARD_SIZE = 8;

// drawBoard constants
const int VERTEX_COUNT = BOARD_SIZE * BOARD_SIZE * 6;
extern float boardVertices[VERTEX_COUNT * 5];


extern map<PieceType, vector<pair<int, int>>> validJumps;
void initValidJumps();