#include <glad/glad.h>
#include <GLFW/glfw3.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <iostream>
#include <map>
#include <string>

#include "board.h"
#include "constants.h"
#include "variables.h"
#include "piece.h"
#include "callbacks.h"
#include "shader.h"
#include "moves.h"
#include "render.h"
#include "memory.h"

using namespace std;

// MAIN
int main(){
  initBoard();
  initValidJumps();

  // 1. GLFW Setup
  if (!glfwInit()) {
    cout << "GLFW init failed\n";
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

  GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Chess Engine", NULL, NULL);
  if (!window){
    cout << "Window creation failed\n";
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);

  // 2. GLAD
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    cout << "GLAD init failed\n";
    return -1;
  }

  glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

  // Enable transparency for PNG pieces
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // Set input callbacks
  glfwSetMouseButtonCallback(window, mouseButtonCallback);

  generateBoard();
  initTextures();
  initShaders();

  //Game Loop
  while (!glfwWindowShouldClose(window)) {

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw board
    drawBoard();

    
    // Highlight selected square.
    // Board space → view space: viewRow = (BOARD_SIZE - 1) - boardRow
    if (pieceSelected){
      int selViewRow = (BOARD_SIZE - 1) - selectedRow;
      drawHighlight(boardShader, selectedCol, selViewRow, 0.9f, 0.9f, 0.2f);

      for (auto it : validMoves) {
        int viewRow = (BOARD_SIZE - 1) - it.first;
        drawHighlight(boardShader, it.second, viewRow, 0.8f, 0.2f, 0.2f);
      }
    }

    // Draw pieces
    for (int row = 0; row < BOARD_SIZE; row++) {
      for (int col = 0; col < BOARD_SIZE; col++) {
        Piece piece = board[row][col];
        if (piece.type != PieceType::NONE && textures.count(piece)) {
          // board[0] is visually the TOP row, so flip
          int renderRow = BOARD_SIZE - 1 - row;
          drawPiece(pieceShader, textures[piece], col, renderRow);
        }
      }
    }
    
    if(isPromote)
        showPromotionMenu();
          
    
    glfwSwapBuffers(window);
    glfwPollEvents();
  }


  //Cleanup 
  glDeleteVertexArrays(1, &boardVAO);
  glDeleteBuffers(1, &boardVBO);
  glDeleteVertexArrays(1, &pieceVAO);
  glDeleteProgram(boardShader);
  glDeleteProgram(pieceShader);
  glfwTerminate();
  return 0;
}