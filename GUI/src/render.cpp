#include "render.h"
#include <memory.h>

float boardVertices[BOARD_VERTEX_FLOATS];

void initializeBoard(){
    int idx = 0;
    constexpr float sq = 2.0f / BOARD_SIZE;

    for (int row = 0; row < BOARD_SIZE; row++){
        for (int col = 0; col < BOARD_SIZE; col++){

            float x0 = -1.0f + col * sq;
            float y0 = -1.0f + row * sq;
            float x1 = x0+sq;
            float y1 = y0+sq;

            float r, g, b;

            if ((row+col) & 1){
                r = 0.933f;
                g = 0.933f;
                b = 0.824f;
            } else {
                r = 0.463f;
                g = 0.588f;
                b = 0.337f;
            }

            float quad[] ={
                x0,y0,r,g,b,
                x1,y0,r,g,b,
                x1,y1,r,g,b,

                x0,y0,r,g,b,
                x1,y1,r,g,b,
                x0,y1,r,g,b
            };

            memcpy(boardVertices + idx, quad, sizeof(quad));
            idx += 30;
        }
    }

    
    // Board
    

    glGenVertexArrays(1,&boardVAO);
    glGenBuffers(1,&boardVBO);
    glBindVertexArray(boardVAO);
    glBindBuffer(GL_ARRAY_BUFFER,boardVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(boardVertices), boardVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    
    // Pieces
    

    glGenVertexArrays(1,&pieceVAO);
    glGenBuffers(1,&pieceVBO);
    glBindVertexArray(pieceVAO);
    glBindBuffer(GL_ARRAY_BUFFER,pieceVBO);
    glBufferData(GL_ARRAY_BUFFER, 24*sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    // Highlights
    

    glGenVertexArrays(1,&highlightVAO);
    glGenBuffers(1,&highlightVBO);
    glBindVertexArray(highlightVAO);
    glBindBuffer(GL_ARRAY_BUFFER,highlightVBO);
    glBufferData(GL_ARRAY_BUFFER, 30*sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT,GL_FALSE, 5*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}



void drawBoard(){
    glUseProgram(boardShader);
    glBindVertexArray(boardVAO);
    glDrawArrays(GL_TRIANGLES,0,VERTEX_COUNT);
}


void drawPiece(GLuint shader, GLuint texture, int col, int row){
    constexpr float sq = 2.0f/BOARD_SIZE;
    float x0 = -1.0f + col*sq;
    float y0 = -1.0f + row*sq;
    float x1 = x0 + sq;
    float y1 = y0 + sq;

    float vertices[] = {
        x0,y0,0,0,
        x1,y0,1,0,
        x1,y1,1,1,

        x0,y0,0,0,
        x1,y1,1,1,
        x0,y1,0,1
    };

    glBindBuffer(GL_ARRAY_BUFFER,pieceVBO);
    glBufferSubData( GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glUseProgram(shader);
    glBindTexture(GL_TEXTURE_2D,texture);
    glBindVertexArray(pieceVAO);
    glDrawArrays(GL_TRIANGLES,0,6);
}

// ------------------------------------------------------------

void drawHighlight(GLuint shader, int col, int row, float r, float g, float b){
    constexpr float sq = 2.0f / BOARD_SIZE;
    float x0 = -1.0f + col*sq;
    float y0 = -1.0f + row*sq;
    float x1 = x0 + sq;
    float y1 = y0 + sq;

    float vertices[] ={
        x0,y0,r,g,b,
        x1,y0,r,g,b,
        x1,y1,r,g,b,

        x0,y0,r,g,b,
        x1,y1,r,g,b,
        x0,y1,r,g,b
    };

    glBindBuffer(GL_ARRAY_BUFFER,highlightVBO);
    glBufferSubData( GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glUseProgram(shader);
    glBindVertexArray(highlightVAO);
    glDrawArrays(GL_TRIANGLES,0,6);

}