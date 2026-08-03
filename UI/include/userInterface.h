#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>


#include <shader.h>
#include <textures.h>
#include <render.h>
#include <constants.h>
#include <masks.h>
#include <bitboard.h>

//Foward Declaration
class MoveList;

// Main class
class UserInterface{

private:

    GLFWwindow* window;
    bool userDidAction = false;
    int row, col;
    friend void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
    void handleMouseClick(int button, int action, int mods);
    void drawPromotionMenu(Square promotionSquare, Color color) const;


public:

    UserInterface();

    ~UserInterface(); // not defined yet

    void draw(BitBoard& board, Square fromSquare, MoveList& validMoves,
              bool awaitingPromotion = false, Square promotionSquare = NO_SQUARE,
              Color promotionColor = WHITE) const;

    bool shouldClose();

    bool listenToUserAction();

    Square getClickedSquare();

    void resetListener();

};


void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);