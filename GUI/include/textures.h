#pragma once
#include <string>
#include <map>
#include "bitboard.h"

using namespace std;

unsigned int loadTexture(const string &path);
void initTextures();
extern map<pair<PieceType, Color>, unsigned int> textures;

// void drawPiece(unsigned int shaderProgram, unsigned int texture, int col, int row);
// void drawHighlight(unsigned int shaderProgram, int col, int row, float r, float g, float b);
