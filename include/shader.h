#pragma once 

extern const char *boardVertSrc;
extern const char *boardFragSrc;
extern const char *pieceVertSrc;
extern const char *pieceFragSrc;
unsigned int compileShader(unsigned int type, const char *src);
unsigned int createProgram(const char *vertSrc, const char *fragSrc);

extern unsigned int boardShader;
extern unsigned int pieceShader;
void initShaders();
