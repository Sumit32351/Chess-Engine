#pragma once
#include <string>
#include <map>
#include "board.h"

using namespace std;

unsigned int loadTexture(const string &path);
void drawPiece(unsigned int shaderProgram, unsigned int texture, int col, int row);
void drawHighlight(unsigned int shaderProgram, int col, int row, float r, float g, float b);

void initTextures();
extern map<Piece, unsigned int> textures;