#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "bitboard.h"
#include "moveOrder.h"
#include "masks.h"

#include <algorithm>
#include <climits>

constexpr int MATE = 32000;

int material_count(const BitBoard& board){
    int scoreMine = 0;
    int scoreOther = 0;

    for(int i = 0; i < 6; ++i){
        scoreMine += PIECE_VALUE[i] * __builtin_popcountll(board.bitboards[board.turn][i]);
        scoreOther+=PIECE_VALUE[i] * __builtin_popcountll(board.bitboards[1 - board.turn][i]);
    }

    return scoreMine - scoreOther;
}

int negamax(BitBoard& board, int depth, int alpha, int beta, int ply){

    if(depth == 0)
        return material_count(board);

    MoveList list;
    GenerateMoves(board, list);

    int best = INT_MIN;
    bool foundLegalMove = false;

    for(int i = 0; i < list.size(); ++i){
        if(!board.MakeMove(list[i]))
            continue;

        foundLegalMove = true;

        int score = -negamax(board, depth - 1, -beta, -alpha, ply+1);
        board.UnMakeMove(list[i]);

        best = std::max(best, score);
        alpha = std::max(alpha, best);
        if(alpha >= beta)
            break;
    }

    // No legal moves
    if(!foundLegalMove){
        
        if(board.is_square_attacked(static_cast<Square>(__builtin_ctzll(board.bitboards[board.turn][KING])), board.turn))
            return -MATE + ply;

        return 0; 
    }

    return best;
}


uint16_t best_move(BitBoard& board, int depth){
    MoveList list;
    GenerateMoves(board, list);
    std::sort(list.begin(), list.end(), [&](const uint64_t& a, const uint64_t& b){
        uint64_t attacker1 = board.board[(a&from_mask)>>10];
        uint64_t victim1 = board.board[(a&to_mask)>>4];
        uint64_t attacker2 = board.board[(b&from_mask)>>10];
        uint64_t victim2 = board.board[(b&to_mask)>>4];

        return moveOrder[attacker1][victim1] > moveOrder[attacker2][victim2];
    });

    int alpha = INT_MIN;
    int beta = INT_MAX;

    int bestScore = INT_MIN;
    uint16_t bestMove = 0;

    for(int i = 0; i < list.size(); ++i){
        if(!board.MakeMove(list[i]))
            continue;

        int score = -negamax(board, depth - 1, -beta, -alpha, 1);
        board.UnMakeMove(list[i]);

        if(score > bestScore){
            bestScore = score;
            bestMove = list[i];
        }

        alpha = std::max(alpha, bestScore);
    }

    return bestMove;
}