#include "engine.h"
#include "lazySMP.h"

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

void Engine::allLegalMoves(const BitBoard& B, MoveList& moves_list){
    MoveList candidates;
    GenerateMoves(B, candidates);

    BitBoard copy = B;
    for(int i = 0; i < candidates.size(); ++i){
        if(copy.MakeMove(candidates[i])){
            copy.UnMakeMove(candidates[i]);
            moves_list.push_back(candidates[i]);
        }
    }
}

void Engine::setThreads(size_t n){
    threads = n > 0 ? n : 1;
}

void Engine::setHashMB(size_t sizeMB){
    tt = TranspositionTable(sizeMB > 0 ? sizeMB : 1);
}

void Engine::newGame(){
    tt.clear();
}

uint16_t Engine::getBestMove(BitBoard& B, size_t maxTimeMs, size_t maxDepth, size_t softTimeMs) {
    return best_move_smp(B, tt, maxTimeMs, maxDepth, threads, softTimeMs);
}

GAME_STATUS Engine::checkGameStatus(BitBoard& board) const {
    if(board.halfmove >= 100 || board.is_threefold_repitition() || board.is_insufficient_material()) return DRAW;

    MoveList moves;
    GenerateMoves(board, moves);

    bool hasLegalMove = false;
    for(int i = 0; i < moves.size(); ++i){
        if(board.MakeMove(moves[i])){
            board.UnMakeMove(moves[i]);
            hasLegalMove = true;
            break;
        }
    }

    if(!hasLegalMove)
        return board.kingIncheck() ? MATE : DRAW;

    return RUNNING;
}
