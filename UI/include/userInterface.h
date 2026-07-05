#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>


#include "bitboard.h"
#include "shader.h"
#include "textures.h"
#include "render.h"
#include "constants.h"
#include "masks.h"


using namespace std;

class UserInterface{

private:
    GLFWwindow* window;
    bool userDidAction = false;
    int row, col;
    friend void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
    void handleMouseClick(int button, int action, int mods);

public:

    UserInterface();

    ~UserInterface(); // not defined yet

    void draw(BitBoard& board, Square fromSquare, MoveList& validMoves) const;

    bool shouldClose();

    bool listenToUserAction();

    uint8_t getClickedSquare();

    void resetListener();

};


void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);