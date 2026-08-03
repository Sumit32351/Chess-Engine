#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "constants.h"
#include "shader.h"


constexpr int VERTICES_PER_SQUARE = 6;
constexpr int FLOATS_PER_VERTEX   = 5;
constexpr int VERTEX_COUNT = BOARD_SIZE * BOARD_SIZE * VERTICES_PER_SQUARE;

constexpr int BOARD_VERTEX_FLOATS = VERTEX_COUNT * FLOATS_PER_VERTEX;

extern float boardVertices[BOARD_VERTEX_FLOATS];

namespace {
    GLuint boardVAO = 0;
    GLuint boardVBO = 0;

    GLuint pieceVAO = 0;
    GLuint pieceVBO = 0;

    GLuint highlightVAO = 0;
    GLuint highlightVBO = 0;

}


void initializeBoard();

void drawBoard();

void drawPiece(GLuint shader, GLuint texture, int col, int row);

void drawHighlight(GLuint shader, int col, int row, float r, float g, float b);