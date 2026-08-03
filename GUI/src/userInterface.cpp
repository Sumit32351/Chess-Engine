#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include <userInterface.h>
#include <movelist.h>


void UserInterface::handleMouseClick(int button, int action, int mods){

    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    userDidAction = true;
    // Screen pixel (0,0) is top-left, but board row 0 (rank 1/white) is rendered
    // at the bottom of the window, so flip the pixel row before storing it.
    col = max(0, min(BOARD_SIZE-1, (int)(mouseX / (WINDOW_WIDTH / BOARD_SIZE))));
    row = BOARD_SIZE - 1 - max(0, min(7, (int)(mouseY / (WINDOW_HEIGHT / BOARD_SIZE))));
    // cout<< row<< " "<< col << std::endl;

}

UserInterface::UserInterface(){
    //1. GLFW Setup
    if (!glfwInit())
        throw std::runtime_error("Failed to initialize GLFW\n");
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Chess Engine", NULL, NULL);

    if (!window){
        glfwTerminate();
        throw std::runtime_error("Failed to create window\n");
    }

    glfwMakeContextCurrent(window);

    // 2. GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        throw std::runtime_error("Falied init GLAD\n");


    // Use the actual framebuffer size, not the window's logical size, since
    // on HiDPI displays the framebuffer is larger than WINDOW_WIDTH/HEIGHT.
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    // Enable transparency for PNG pieces
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Set input callbacks
    glfwSetWindowUserPointer(window, this);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    initTextures();
    initShaders();
    initializeBoard();
}

UserInterface::~UserInterface(){
    //Cleanup 
    glDeleteVertexArrays(1, &boardVAO);
    glDeleteBuffers(1, &boardVBO);
    glDeleteVertexArrays(1, &pieceVAO);
    glDeleteProgram(boardShader);
    glDeleteProgram(pieceShader);
    glfwTerminate();
}

void UserInterface::draw(BitBoard& B, Square fromSquare, MoveList& validMoves,
                          bool awaitingPromotion, Square promotionSquare, Color promotionColor) const {

  if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) 
      glfwSetWindowShouldClose(window, true);

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);


  //Check where this is defined 
  drawBoard();

  // Highlight selected square.(before piece drawin to prevent covering the pieces)
  // Board space == view space: rank 0 (a1) renders at the bottom of the window.
  if (fromSquare >= 0){

      drawHighlight(boardShader, fromSquare%8, fromSquare/8, 0.9f, 0.9f, 0.2f);

      for(int i=0; i<validMoves.size(); ++i){
          uint8_t toSquare = (validMoves[i] & to_mask) >> 4;
          drawHighlight(boardShader, toSquare%8, toSquare/8, 0.8f, 0.2f, 0.2f);
      }
  }


  //draw pieces
  for (int row = 0; row < BOARD_SIZE; row++) {
      for (int col = 0; col < BOARD_SIZE; col++) {
        PieceType piece = B.board[row*8 + col];
        Color color = B.color[row*8 + col];

        if (piece != NONE)
          // board[0] (rank 1/white) renders at the bottom of the window; no flip needed.
          drawPiece(pieceShader, textures[make_pair(piece, color)], col, row);
      }
  }


  if(awaitingPromotion)
      drawPromotionMenu(promotionSquare, promotionColor);

  glfwSwapBuffers(window);

}


void UserInterface::drawPromotionMenu(Square promotionSquare, Color color) const {
    static const PieceType order[4] = {QUEEN, ROOK, BISHOP, KNIGHT};

    int col = promotionSquare % 8;
    int destRow = promotionSquare / 8;
    int direction = (color == WHITE) ? -1 : 1;

    for(int i = 0; i < 4; ++i){
        int row = destRow + direction * i;
        drawHighlight(boardShader, col, row, 0.15f, 0.15f, 0.15f);
        drawPiece(pieceShader, textures[make_pair(order[i], color)], col, row);
    }
}


bool UserInterface::shouldClose(){
    return glfwWindowShouldClose(window);
}

bool UserInterface::listenToUserAction(){
    glfwPollEvents();
    return userDidAction;
}

Square UserInterface::getClickedSquare(){
    return static_cast<Square>(8*row + col);
}

void UserInterface::resetListener(){
    userDidAction = false;

}


/// Intermediary 
void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods){

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        UserInterface* UI = static_cast<UserInterface*>(glfwGetWindowUserPointer(window));
        UI->handleMouseClick(button, action, mods);
    }
    
}