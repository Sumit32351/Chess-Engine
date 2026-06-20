#include <vector>
#include <utility>
#include "board.h"

using namespace std;

bool pieceSelected=false;
int selectedRow = -1;
int selectedCol = -1;
bool isPromote = false;
int promotionRow = -1;
int promotionCol = -1;


vector<bool> bCastle{true, true};  // index 0->queen side castle, index 1->king side castle  
vector<bool> wCastle{true, true}; 
vector<int> bPawn(8, 0);
vector<int> wPawn(8,0);
vector<pair<int, int>> validMoves;

bool enPassant = false;
int enPassantRow = -1;
int enPassantCol = -1;
int bCol=-1;
int bRow=-1;