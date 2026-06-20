#pragma once

enum PieceType { NONE, KING, KNIGHT, QUEEN, BISHOP, kROOK, qROOK, PAWN};
enum Color { BLACK, WHITE, NO_COLOR };

struct Piece{
    PieceType type;
    Color color;
  
    bool operator<(const Piece &other) const {
      if (type != other.type)
        return type < other.type;
      return color < other.color;
    }

};

extern Piece board[8][8];
extern Color turn;

void initBoard();
void generateBoard();
