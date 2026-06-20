#include "board.h"
#include "constants.h"
#include "memory.h"
#include <glad/glad.h>

Piece board[8][8];
Color turn = Color::WHITE;

void initBoard() {
    for (int i = 0; i < 8; ++i)
      for (int j = 0; j < 8; ++j)
        board[i][j] = {PieceType::NONE, Color::NO_COLOR};
  
    board[7][0] = {PieceType::qROOK, Color::WHITE};
    board[7][1] = {PieceType::KNIGHT, Color::WHITE};
    board[7][2] = {PieceType::BISHOP, Color::WHITE};
    board[7][3] = {PieceType::QUEEN, Color::WHITE};
    board[7][4] = {PieceType::KING, Color::WHITE};
    board[7][5] = {PieceType::BISHOP, Color::WHITE};
    board[7][6] = {PieceType::KNIGHT, Color::WHITE};
    board[7][7] = {PieceType::kROOK, Color::WHITE};
  
    board[0][0] = {PieceType::qROOK, Color::BLACK};
    board[0][1] = {PieceType::KNIGHT, Color::BLACK};
    board[0][2] = {PieceType::BISHOP, Color::BLACK};
    board[0][3] = {PieceType::QUEEN, Color::BLACK};
    board[0][4] = {PieceType::KING, Color::BLACK};
    board[0][5] = {PieceType::BISHOP, Color::BLACK};
    board[0][6] = {PieceType::KNIGHT, Color::BLACK};
    board[0][7] = {PieceType::kROOK, Color::BLACK};
  
    for (int j = 0; j < 8; ++j){
      board[6][j] = {PieceType::PAWN, Color::WHITE};
      board[1][j] = {PieceType::PAWN, Color::BLACK};
    }
}

void generateBoard() {
  int idx = 0;
  float sq = 2.0f / 8.0f;
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      float x0 = -1.0f + col * sq;
      float y0 = -1.0f + row * sq;
      float x1 = x0 + sq;
      float y1 = y0 + sq;

      // Color (light or dark)
      float r, g, b;
      if ((row + col) % 2 == 1) {
        r = 0.933f; g = 0.933f; b = 0.824f;
      } else {
        r = 0.463f; g = 0.588f; b = 0.337f;
      }

      // First triangle
      boardVertices[idx++] = x0; boardVertices[idx++] = y0; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;
      boardVertices[idx++] = x1; boardVertices[idx++] = y0; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;
      boardVertices[idx++] = x1; boardVertices[idx++] = y1; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;

      
      // Second triangle
      boardVertices[idx++] = x0; boardVertices[idx++] = y0; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;
      boardVertices[idx++] = x1; boardVertices[idx++] = y1; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;
      boardVertices[idx++] = x0; boardVertices[idx++] = y1; boardVertices[idx++] = r; boardVertices[idx++] = g; boardVertices[idx++] = b;
    }
  }

  // Generate VAOs and VBOs once
  glGenVertexArrays(1, &boardVAO);
  glGenBuffers(1, &boardVBO);
  glBindVertexArray(boardVAO);
  glBindBuffer(GL_ARRAY_BUFFER, boardVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(boardVertices), boardVertices, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(2 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glBindVertexArray(0);

  glGenVertexArrays(1, &pieceVAO);
}