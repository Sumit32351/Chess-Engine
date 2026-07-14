#pragma once
#include "bitboard.h"
#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "transpositionTable.h"

enum GAME_STATUS {RUNNING, MATE, DRAW};

class Engine{
private:
    // Persists across moves for the lifetime of this Engine (and thus the game),
    // so search results from earlier plies keep paying off on later moves.
    TranspositionTable tt;

public:
    // given a board state, square, move list ; ## ADD ## the legalmoves to this list
    void legalMovesForSquare(const BitBoard& B, const Square square, MoveList& moves_list);

    // called for best move cant be const as engine makes changes to board state
    //to determine best move
    uint16_t getBestMove(BitBoard& B);

    //yet to implement
    GAME_STATUS checkGameStatus(BitBoard& board) const;

};