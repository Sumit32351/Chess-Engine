#include <map>
#include <vector>
#include <utility>
#include "constants.h"

using namespace std;

float boardVertices[VERTEX_COUNT * 5];

map<PieceType, vector<pair<int, int>>> validJumps;

void initValidJumps() {
    validJumps[kROOK] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    validJumps[qROOK] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    validJumps[BISHOP] = {{-1, 1}, {-1, -1}, {1, -1}, {1, 1}};
    validJumps[QUEEN] = {{1, 0},  {-1, 0},  {0, 1},  {0, -1}, {-1, 1}, {-1, -1}, {1, -1}, {1, 1}};
    validJumps[KING] = {{1, 0},  {-1, 0},  {0, 1},  {0, -1}, {-1, 1}, {-1, -1}, {1, -1}, {1, 1}};
    validJumps[KNIGHT] = {{2, -1}, {2, 1},  {-2, 1}, {-2, -1}, {1, 2},  {1, -2}, {-1, 2}, {-1, -2}};
    validJumps[PAWN] = {{1, 0}, {-1, 0}};
}
  