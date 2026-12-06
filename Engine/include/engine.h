#pragma once

#include <cstdint>
#include <bitboard.h>
#include <movelist.h>
#include <moveGenerator.h>
#include <moveEvaluation.h>
#include <transpositionTable.h>
#include <lazySMP.h>

enum GAME_STATUS {RUNNING, MATE, DRAW};

class Engine{
private:
    // Persists across moves for the lifetime of this Engine (and thus the game),
    // so search results from earlier plies keep paying off on later moves.
    TranspositionTable tt;

    // search threads, 1 by default (UCI convention) - set through the Threads option
    size_t threads = 1;

public:
    void setThreads(size_t n);

    // rebuilds the transposition table at the new size (drops its contents)
    void setHashMB(size_t sizeMB);

    // forgets everything learned from the previous game
    void newGame();

    // given a board state, square, move list ; ## ADD ## the legalmoves to this list
    void legalMovesForSquare(const BitBoard& B, const Square square, MoveList& moves_list);

    // given a board state ; ## ADD ## every legal move for the side to move to this list
    void allLegalMoves(const BitBoard& B, MoveList& moves_list);

    // called for best move cant be const as engine makes changes to board state
    //to determine best move. Both limits apply at once - the search stops at
    //whichever of maxTimeMs / maxDepth is reached first. softTimeMs (0 = same as
    //maxTimeMs) is the point after which no new iteration is started.
    uint16_t getBestMove(BitBoard& B, size_t maxTimeMs = 5000, size_t maxDepth = MAX_PLY, size_t softTimeMs = 0);

    //yet to implement
    GAME_STATUS checkGameStatus(BitBoard& board) const;

};