#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <iostream>
#include "board.h"
#include "memory.h"
#include <map>


using namespace std;

// LOAD TEXTURE FROM PNG
// ============================================================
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
  
    if (data) {
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
      glGenerateMipmap(GL_TEXTURE_2D);
    } else 
      cout << "Failed to load texture: " << path << endl;
    
  
    stbi_image_free(data);
    return texID;
}

// ============================================================
// DRAW A SINGLE PIECE
// ============================================================



// Highligt a square


// ── 6. Load Textures ─────────────────────────────────────
  // Map piece character to texture ID

map<Piece, unsigned int> textures;

void initTextures() {
    textures[{PieceType::KING, Color::WHITE}]   = loadTexture("assets/pieces/wK.png");
    textures[{PieceType::QUEEN, Color::WHITE}]  = loadTexture("assets/pieces/wQ.png");
    textures[{PieceType::kROOK, Color::WHITE}]   = loadTexture("assets/pieces/wR.png");
    textures[{PieceType::qROOK, Color::WHITE}]   = loadTexture("assets/pieces/wR.png");
    textures[{PieceType::BISHOP, Color::WHITE}] = loadTexture("assets/pieces/wB.png");
    textures[{PieceType::KNIGHT, Color::WHITE}] = loadTexture("assets/pieces/wN.png");
    textures[{PieceType::PAWN, Color::WHITE}]   = loadTexture("assets/pieces/wP.png");
    textures[{PieceType::KING, Color::BLACK}]   = loadTexture("assets/pieces/bK.png");
    textures[{PieceType::QUEEN, Color::BLACK}]  = loadTexture("assets/pieces/bQ.png");
    textures[{PieceType::qROOK, Color::BLACK}]   = loadTexture("assets/pieces/bR.png");
    textures[{PieceType::kROOK, Color::BLACK}]   = loadTexture("assets/pieces/bR.png");
    textures[{PieceType::BISHOP, Color::BLACK}] = loadTexture("assets/pieces/bB.png");
    textures[{PieceType::KNIGHT, Color::BLACK}] = loadTexture("assets/pieces/bN.png");
    textures[{PieceType::PAWN, Color::BLACK}]   = loadTexture("assets/pieces/bP.png");
}