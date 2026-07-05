#include "engine.h"

void Engine::legalMovesForSquare(const BitBoard& B, const Square square, MoveList& moves_list){
    generateMovesForSquare(B, moves_list, square);
}

uint16_t Engine::getBestMove(BitBoard& board) {
    return best_move(board, 6);
}

GAME_STATUS Engine::checkGameStatus(BitBoard& board) const{
    if(board.halfmove == 50) return DRAW;

    MoveList moves;
    GenerateMoves(board, moves);

    if(board.kingIncheck()){

        if(moves.size() == 0)
            return MATE;

        return DRAW;
    }
    return RUNNING;

}
