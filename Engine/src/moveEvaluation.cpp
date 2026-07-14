#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "bitboard.h"
#include "masks.h"

#include <algorithm>
#include <climits>
#include <chrono>

constexpr int MATE = 32000;
constexpr int INF = 1000000000;

// Classic phase weighting (rook=2, bishop=1, queen=4, knight=1 per side, 24 total
// at full material) - used only to pick the midgame/endgame half of the king PST.
constexpr int ENDGAME_PHASE_THRESHOLD = 12;

static int gamePhase(const BitBoard& board){
    int phase = 0;
    for(int color = 0; color < 2; ++color){
        phase += 2 * __builtin_popcountll(board.bitboards[color][ROOK]);
        phase += 1 * __builtin_popcountll(board.bitboards[color][BISHOP]);
        phase += 4 * __builtin_popcountll(board.bitboards[color][QUEEN]);
        phase += 1 * __builtin_popcountll(board.bitboards[color][KNIGHT]);
    }
    return phase;
}

// PST arrays are laid out as black-half (index 0-63) then white-half (64-127),
// written top-down starting at rank 8 - XOR 56 flips the rank bits to match.
static inline int pstIndex(int color, int square){
    return 64 * color + (square ^ 56);
}

int evaluate(const BitBoard& board){
    int scoreMine = 0;
    int scoreOther = 0;

    for(int i = 0; i < 6; ++i){
        scoreMine += PIECE_VALUE[i] * __builtin_popcountll(board.bitboards[board.turn][i]);
        scoreOther+=PIECE_VALUE[i] * __builtin_popcountll(board.bitboards[1 - board.turn][i]);
    }

    static const int64_t* const PST[6] = {
        ROOK_SCORE_BOARD, BISHOP_SCORE_BOARD, QUEEN_SCORE_BOARD,
        KNIGHT_SCORE_BOARD, nullptr /* KING handled separately below */, PAWN_SCORE_BOARD
    };

    bool endgame = gamePhase(board) <= ENDGAME_PHASE_THRESHOLD;

    for(int color = 0; color < 2; ++color){
        int& score = (color == board.turn) ? scoreMine : scoreOther;

        for(int piece = 0; piece < 6; ++piece){
            uint64_t bb = board.bitboards[color][piece];

            while(bb){
                int square = __builtin_ctzll(bb);
                bb &= bb - 1;

                if(piece == KING){
                    int kingIndex = pstIndex(color, square) + (endgame ? 128 : 0);
                    score += static_cast<int>(KING_MIDGAME_ENDGAME[kingIndex]);
                } else {
                    score += static_cast<int>(PST[piece][pstIndex(color, square)]);
                }
            }
        }
    }

    return scoreMine - scoreOther;
}

int negamax(BitBoard& board, int depth, int alpha, int beta, int ply, long long& nodes, 
    std::chrono::steady_clock::time_point deadline, bool& stopped){

    if(stopped)
        return 0;

    // Checking the clock is relatively expensive, so every 4096 nodes.
    if((++nodes & 4095) == 0 && std::chrono::steady_clock::now() >= deadline){
        stopped = true;
        return 0;
    }

    if(depth == 0)
        return quiescence_search(board, alpha, beta);

    MoveList list;
    GenerateMoves(board, list);

    int best = -INF;
    bool foundLegalMove = false;

    for(int i = 0; i < list.size(); ++i){
        if(!board.MakeMove(list[i]))
            continue;

        foundLegalMove = true;

        int score = -negamax(board, depth - 1, -beta, -alpha, ply+1, nodes, deadline, stopped);
        board.UnMakeMove(list[i]);

        // The subtree we just returned from was abandoned mid-search - its score
        // isn't trustworthy, so unwind with whatever this node had before it.
        if(stopped)
            return best;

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


uint16_t best_move(BitBoard& B, int minDepth, int maxTimeMs){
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


    //Iterative Deepening
    uint16_t bestMove = list.size() > 0 ? list[0] : 0;

    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(maxTimeMs);
    long long nodes = 0;
    bool stopped = false;

    for(int depth = 1; ; ++depth){
        // Below minDepth we always finish the iteration, no matter the clock -
        // guarantees a minimum search quality even under a tight time budget.
        // (An unreachable deadline keeps negamax's internal check from firing too.)
        bool timeLimited = depth > minDepth;

        if(timeLimited && std::chrono::steady_clock::now() >= deadline)
            break;

        auto effectiveDeadline = timeLimited ? deadline : std::chrono::steady_clock::time_point::max();

        int alpha = -INF;
        int beta = INF;
        int bestScore = -INF;
        int bestIndex = -1;

        for(int i = 0; i < list.size(); ++i){
            if(!B.MakeMove(list[i]))
                continue;

            int score = -negamax(B, depth - 1, -beta, -alpha, 1, nodes, effectiveDeadline, stopped);
            B.UnMakeMove(list[i]);

            if(stopped)
                break;

            if(score > bestScore){
                bestScore = score;
                bestIndex = i;
            }

            alpha = std::max(alpha, bestScore);
        }

        // This iteration didn't finish - its partial ordering across root moves
        // isn't a fair comparison, so keep the previous (fully-searched) depth's move.
        if(stopped)
            break;

        // Search the previous iteration's best move first next time around -
        // this is what lets iterative deepening prune more without a TT.
        if(bestIndex >= 0){
            bestMove = list[bestIndex];
            std::swap(list[0], list[bestIndex]);
        }
    }

    return bestMove;
}

int quiescence_search(BitBoard& B, int alpha, int beta){
    int stand_pat = evaluate(B);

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
