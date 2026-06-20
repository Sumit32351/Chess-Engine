#pragma once

void drawBoard();
void drawPiece(unsigned int shaderProgram, unsigned int texture, int col, int row);
void drawHighlight(unsigned int shaderProgram, int col, int row, float r, float g, float b);