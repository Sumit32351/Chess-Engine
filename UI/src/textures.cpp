#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <iostream>
#include <map>
#include "textures.h"

// LOAD TEXTURE FROM PNG
unsigned int loadTexture(const string &path) {
    unsigned int texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
  
    // Texture wrapping and filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  
    // Load image using stb_image
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true); // flip because OpenGL Y is flipped
    unsigned char *data = stbi_load(path.c_str(), &width, &height, &channels, 4);
  
    if (data){
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
      glGenerateMipmap(GL_TEXTURE_2D);
    } else 
      //Manage this error handling later.
      throw std::runtime_error("Failed to load texture");
    
    stbi_image_free(data);
    return texID;
}


// Load Textures 
// Map piece character to texture ID


map<pair<PieceType, Color>, unsigned int> textures;
void initTextures(){
    textures[{KING, WHITE}]   = loadTexture("assets/pieces/wK.png");
    textures[{QUEEN, WHITE}]  = loadTexture("assets/pieces/wQ.png");
    textures[{ROOK, WHITE}]   = loadTexture("assets/pieces/wR.png");
    textures[{BISHOP, WHITE}] = loadTexture("assets/pieces/wB.png");
    textures[{KNIGHT, WHITE}] = loadTexture("assets/pieces/wN.png");
    textures[{PAWN, WHITE}]   = loadTexture("assets/pieces/wP.png");
    textures[{KING, BLACK}]   = loadTexture("assets/pieces/bK.png");
    textures[{QUEEN, BLACK}]  = loadTexture("assets/pieces/bQ.png");
    textures[{ROOK, BLACK}]   = loadTexture("assets/pieces/bR.png");
    textures[{BISHOP, BLACK}] = loadTexture("assets/pieces/bB.png");
    textures[{KNIGHT, BLACK}] = loadTexture("assets/pieces/bN.png");
    textures[{PAWN, BLACK}]   = loadTexture("assets/pieces/bP.png");
}