#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

using namespace std;

// Board shader — position + color
const char *boardVertSrc = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    layout (location = 1) in vec3 aColor;
    out vec3 vColor;
    void main(){
        gl_Position = vec4(aPos, 0.0, 1.0);
        vColor = aColor;
    }
)";

const char *boardFragSrc = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 FragColor;
    void main(){
        FragColor = vec4(vColor, 1.0);
    }
)";

// Piece shader — position + UV coordinates + texture
const char *pieceVertSrc = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    layout (location = 1) in vec2 aUV;
    out vec2 vUV;
    void main(){
        gl_Position = vec4(aPos, 0.0, 1.0);
        vUV = aUV;
    }
)";

const char *pieceFragSrc = R"(
    #version 330 core
    in vec2 vUV;
    out vec4 FragColor;
    uniform sampler2D uTexture;
    void main(){
        vec4 color = texture(uTexture, vUV);
        // Discard transparent pixels (PNG background)
        if(color.a < 0.1) discard;
        FragColor = color;
    }
)";

// SHADER HELPERS

unsigned int compileShader(unsigned int type, const char *src) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);
    int ok;
    char log[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      glGetShaderInfoLog(shader, 512, NULL, log);
      cout << log;
    }
    return shader;
}
  
unsigned int createProgram(const char *vertSrc, const char *fragSrc) {
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertSrc);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragSrc);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}


unsigned int boardShader;
unsigned int pieceShader;

void initShaders() {
    boardShader = createProgram(boardVertSrc, boardFragSrc);
    pieceShader = createProgram(pieceVertSrc, pieceFragSrc);
}
