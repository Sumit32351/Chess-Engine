#include "engine.h"

void Engine::legalMovesForSquare(const BitBoard& B, const Square square, MoveList& moves_list){
    MoveList candidates;
    generateMovesForSquare(B, candidates, square);

    BitBoard copy = B;
    for(int i = 0; i < candidates.size(); ++i){
        if(copy.MakeMove(candidates[i])){
            copy.UnMakeMove(candidates[i]);
            moves_list.push_back(candidates[i]);
        }
    }
}

uint16_t Engine::getBestMove(BitBoard& B) {
    return best_move(B, 6);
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
