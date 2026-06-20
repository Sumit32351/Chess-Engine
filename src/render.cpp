#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "shader.h"
#include "board.h"
#include "constants.h"
#include "memory.h"

void drawBoard(){
    glUseProgram(boardShader);
    glBindVertexArray(boardVAO);
    glDrawArrays(GL_TRIANGLES, 0, VERTEX_COUNT);
    return;
}

void drawPiece(unsigned int shaderProgram, unsigned int texture, int col, int row) {
    float sq = 2.0f / BOARD_SIZE;

    float x0 = -1.0f + col * sq;
    float y0 = -1.0f + row * sq;
    float x1 = x0 + sq;
    float y1 = y0 + sq;

    // Position (x,y) + UV (u,v) — 4 floats per vertex
    float vertices[] = {
    // pos          // UV
    x0, y0, 0.0f, 0.0f, // bottom left
    x1, y0, 1.0f, 0.0f, // bottom right
    x1, y1, 1.0f, 1.0f, // top right

    x0, y0, 0.0f, 0.0f, // bottom left
    x1, y1, 1.0f, 1.0f, // top right
    x0, y1, 0.0f, 1.0f  // top left
    };

    glBindVertexArray(pieceVAO);
    glBindBuffer(GL_ARRAY_BUFFER, /* piece VBO passed in */ 0);

    // Upload fresh vertices for this square
    unsigned int VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindTexture(GL_TEXTURE_2D, texture);
    glUseProgram(shaderProgram);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDeleteBuffers(1, &VBO);

    return;
}


void drawHighlight(unsigned int shaderProgram, int col, int row, float r, float g, float b) {
    float sq = 2.0f / BOARD_SIZE;
    float x0 = -1.0f + col * sq;
    float y0 = -1.0f + row * sq;
    float x1 = x0 + sq;
    float y1 = y0 + sq;

    float vertices[] = {x0, y0, r, g, b, x1, y0, r, g, b, x1, y1, r, g, b,
        x0, y0, r, g, b, x1, y1, r, g, b, x0, y1, r, g, b};

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glUseProgram(shaderProgram);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    return;
}
