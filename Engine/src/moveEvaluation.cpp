#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "bitboard.h"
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
        return quiescence_search(board, alpha, beta);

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


uint16_t best_move(BitBoard& B, int depth){
    MoveList list;
    GenerateMoves(B, list);
    std::sort(list.begin(), list.end(), [&](const uint16_t& a, const uint16_t& b){
        uint64_t attacker1 = B.board[(a&from_mask)>>10];
        uint64_t victim1 = (static_cast<Flag>(a & flag_mask) == EN_PASSANT) ? PAWN : B.board[(a&to_mask)>>4];
        uint64_t attacker2 = B.board[(b&from_mask)>>10];
        uint64_t victim2 = (static_cast<Flag>(b & flag_mask) == EN_PASSANT) ? PAWN : B.board[(b&to_mask)>>4];
        int p1 = 0, p2 =0;

        if(B.isCapture(a))
            p1 = moveOrder[attacker1][victim1];

        if(B.isCapture(b))
            p2 =  moveOrder[attacker2][victim2];

        return p1 > p2;
    });

    int alpha = INT_MIN;
    int beta = INT_MAX;

    int bestScore = INT_MIN;
    uint16_t bestMove = 0;

    for(int i = 0; i < list.size(); ++i){
        if(!B.MakeMove(list[i]))
            continue;

        int score = -negamax(B, depth - 1, -beta, -alpha, 1);
        B.UnMakeMove(list[i]);

        if(score > bestScore){
            bestScore = score;
            bestMove = list[i];
        }

        alpha = std::max(alpha, bestScore);
    }

    return bestMove;
}

int quiescence_search(BitBoard& B, int alpha, int beta){
    int stand_pat = material_count(B);

    if(stand_pat >= beta) 
        return beta;

    if(stand_pat > alpha)
        alpha = stand_pat;

    MoveList captures;
    generateCaptures(B, captures);
    std::sort(captures.begin(), captures.end(), [&](const uint16_t& a, const uint16_t& b){
        uint64_t attacker1 = B.board[(a&from_mask)>>10];
        uint64_t victim1 = (static_cast<Flag>(a & flag_mask) == EN_PASSANT) ? PAWN : B.board[(a&to_mask)>>4];
        uint64_t attacker2 = B.board[(b&from_mask)>>10];
        uint64_t victim2 = (static_cast<Flag>(b & flag_mask) == EN_PASSANT) ? PAWN : B.board[(b&to_mask)>>4];
        int p1 = 0, p2 =0;

        if(B.isCapture(a))
            p1 = moveOrder[attacker1][victim1];

        if(B.isCapture(b))
            p2 =  moveOrder[attacker2][victim2];

        return p1 > p2;
    });

    for(const uint16_t& move : captures){
        if(!B.MakeMove(move))
            continue;

        int score = -quiescence_search(B, -beta,-alpha);
        B.UnMakeMove(move);

        if(score >= beta)
            return beta;

        alpha = std::max(alpha, score);
    }

    return alpha;
}

static const int (&generateMoveOrder())[6][6] {
    static int table[6][6];
    static bool initialized = false;

    if (!initialized) {
        for (int i = 0; i < 6; ++i) {
            for (int j = 0; j < 6; ++j) {
                table[i][j] = 10 * PIECE_VALUE[j] - PIECE_VALUE[i];
            }
        }
        initialized = true;
    }
    return table;
}

const int (&moveOrder)[6][6] = generateMoveOrder();
