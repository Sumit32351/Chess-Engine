#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "bitboard.h"
#include "masks.h"

#include <algorithm>
#include <climits>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <vector>

constexpr int MATE = 32000;
constexpr int INF = 1000000000;

// One iterative-deepening iteration's stats, used for the per-depth breakdown
// printed by best_move() - "partial" marks an iteration abandoned mid-search
// when the time budget ran out.
struct DepthStats {
    int depth;
    uint64_t nodes;
    uint64_t qnodes;
    long long time_ms;
    bool partial;
};

// Mate scores are ply-relative (e.g. -MATE + ply), so they must be normalized
// to be ply-independent before storing in the TT, and re-derived on lookup -
// otherwise a mate stored at one ply is misread as a different mate distance
// when probed from another ply.
static int scoreToTT(int score, int ply){
    if(score >= MATE - 1000) return score + ply;
    if(score <= -MATE + 1000) return score - ply;
    return score;
}

static int scoreFromTT(int score, int ply){
    if(score >= MATE - 1000) return score - ply;
    if(score <= -MATE + 1000) return score + ply;
    return score;
}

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

int negamax(BitBoard& board, int depth, int alpha, int beta, int ply, SearchStats& stats,
    std::chrono::steady_clock::time_point deadline, bool& stopped, TranspositionTable& tt){

    if(stopped)
        return 0;

    // Checking the clock is relatively expensive, so every 4096 nodes.
    if((++stats.nodes & 4095) == 0 && std::chrono::steady_clock::now() >= deadline){
        stopped = true;
        return 0;
    }

    int alphaOrig = alpha;
    uint16_t ttMove = 0;

    if(const TTEntry* entry = tt.probe(board.zobrist_key)){
        ttMove = entry->move();

        if(entry->depth() >= static_cast<uint64_t>(depth)){
            stats.tt_hits++;
            // score() returns the raw 16 bits; reinterpret as signed to recover
            // the mate-adjusted (possibly negative) score before de-normalizing.
            int score = scoreFromTT(static_cast<int16_t>(entry->score()), ply);

            TTBound bound = static_cast<TTBound>(entry->bound());
            if(bound == TTBound::EXACT)
                return score;
            else if(bound == TTBound::LOWER_BOUND)
                alpha = std::max(alpha, score);
            else if(bound == TTBound::UPPER_BOUND)
                beta = std::min(beta, score);

            if(alpha >= beta)
                return score;
        }
    }

    if(depth == 0)
        return quiescence_search(board, alpha, beta, stats);

    MoveList list;
    GenerateMoves(board, list);

    // Search the TT move first - the strongest move-ordering signal available,
    // effective at every node rather than just the root.
    if(ttMove != 0){
        for(int i = 0; i < list.size(); ++i){
            if(list[i] == ttMove){
                std::swap(list[0], list[i]);
                break;
            }
        }
    }

    int best = -INF;
    uint16_t bestMoveHere = 0;
    bool foundLegalMove = false;
    int movesSearched = 0;

    for(int i = 0; i < list.size(); ++i){
        if(!board.MakeMove(list[i]))
            continue;

        foundLegalMove = true;
        ++movesSearched;

        int score = -negamax(board, depth - 1, -beta, -alpha, ply+1, stats, deadline, stopped, tt);
        board.UnMakeMove(list[i]);

        // The subtree we just returned from was abandoned mid-search - its score
        // isn't trustworthy, so unwind with whatever this node had before it.
        if(stopped)
            return best;

        if(score > best){
            best = score;
            bestMoveHere = list[i];
        }
        alpha = std::max(alpha, best);
        if(alpha >= beta){
            // Move-ordering quality: a cutoff on the very first move tried is the
            // ideal case (the strongest move was searched first with no wasted work).
            ++stats.cutoffs;
            if(movesSearched == 1)
                ++stats.first_move_cutoffs;
            break;
        }
    }

    // No legal moves
    if(!foundLegalMove){

        if(board.is_square_attacked(static_cast<Square>(__builtin_ctzll(board.bitboards[board.turn][KING])), board.turn))
            return -MATE + ply;

        return 0;
    }

    TTBound bound = (best <= alphaOrig) ? TTBound::UPPER_BOUND
                  : (best >= beta)      ? TTBound::LOWER_BOUND
                  :                       TTBound::EXACT;
    // Pack fields for the new uint64_t-backed TTEntry. The score is masked down
    // to 16 bits (via int16_t) so a negative mate score can't spill into the
    // move/depth fields when store() shifts it into place.
    tt.store(board.zobrist_key,
             bestMoveHere,
             static_cast<uint16_t>(static_cast<int16_t>(scoreToTT(best, ply))),
             static_cast<uint64_t>(depth),
             static_cast<uint64_t>(bound));

    return best;
}


uint16_t best_move(BitBoard& B, TranspositionTable& tt, int minDepth, int maxTimeMs){
    auto start = std::chrono::steady_clock::now();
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
    SearchStats stats;
    bool stopped = false;
    int depth = 1;
    std::vector<DepthStats> depthHistory;
    for(; ; ++depth){
        // Below minDepth we always finish the iteration, no matter the clock -
        // guarantees a minimum search quality even under a tight time budget.
        // (An unreachable deadline keeps negamax's internal check from firing too.)
        bool timeLimited = depth > minDepth;

        if(timeLimited && std::chrono::steady_clock::now() >= deadline)
            break;

        auto effectiveDeadline = timeLimited ? deadline : std::chrono::steady_clock::time_point::max();
        auto iterStart = std::chrono::steady_clock::now();
        uint64_t nodesBefore = stats.nodes;
        uint64_t qnodesBefore = stats.qnodes;

        int alpha = -INF;
        int beta = INF;
        int bestScore = -INF;
        int bestIndex = -1;

        for(int i = 0; i < list.size(); ++i){
            if(!B.MakeMove(list[i]))
                continue;

            int score = -negamax(B, depth - 1, -beta, -alpha, 1, stats, effectiveDeadline, stopped, tt);
            B.UnMakeMove(list[i]);

            if(stopped)
                break;

            if(score > bestScore){
                bestScore = score;
                bestIndex = i;
            }

            alpha = std::max(alpha, bestScore);
        }

        auto iterEnd = std::chrono::steady_clock::now();
        long long iterMs = std::chrono::duration_cast<std::chrono::milliseconds>(iterEnd-iterStart).count();
        depthHistory.push_back({depth, stats.nodes - nodesBefore, stats.qnodes - qnodesBefore, iterMs, stopped});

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

    auto end = std::chrono::steady_clock::now();
    auto time_taken_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count();
    uint64_t totalNodes = stats.nodes + stats.qnodes;
    uint64_t nps = time_taken_ms > 0 ? totalNodes * 1000 / time_taken_ms : totalNodes;

    // Per-depth breakdown: nodes/time per iterative-deepening iteration, plus
    // effective branching factor (nodes[d] / nodes[d-1]) to gauge pruning quality.
    std::cout<<std::right
        <<std::setw(7)<<"Depth"<<std::setw(12)<<"Time(ms)"
        <<std::setw(14)<<"Nodes"<<std::setw(14)<<"QNodes"<<std::setw(10)<<"EBF"<<std::endl;
    uint64_t prevNodes = 0;
    std::cout<<std::fixed<<std::setprecision(2);
    for(const DepthStats& d : depthHistory){
        std::cout<<std::setw(7)<<d.depth<<std::setw(12)<<d.time_ms
            <<std::setw(14)<<d.nodes<<std::setw(14)<<d.qnodes<<std::setw(10);
        if(prevNodes > 0)
            std::cout<<(static_cast<double>(d.nodes) / prevNodes);
        else
            std::cout<<"-";
        if(d.partial)
            std::cout<<"  (partial)";
        std::cout<<std::endl;
        prevNodes = d.nodes;
    }

    double ttHitRate = stats.nodes > 0 ? 100.0 * stats.tt_hits / stats.nodes : 0.0;
    double firstMoveCutoffRate = stats.cutoffs > 0 ? 100.0 * stats.first_move_cutoffs / stats.cutoffs : 0.0;

    // better output format
    std::cout<< "__________________________________"<<std::endl;
    std::cout<<"| Max Depth       |   "<<depth <<std::endl;
    std::cout<<"| Time Taken      |   "<< time_taken_ms << std::endl;
    std::cout<<"| Main Nodes      |   "<< stats.nodes <<std::endl;
    std::cout<<"| QSearch Nodes   |   "<< stats.qnodes <<std::endl;
    std::cout<<"| Total Nodes     |   "<< totalNodes <<std::endl;
    std::cout<<"| NPS             |   "<< nps <<std::endl;
    std::cout<<"| TT hits         |   "<<stats.tt_hits<<" ("<<ttHitRate<<"%)"<<std::endl;
    std::cout<<"| Cutoffs         |   "<<stats.cutoffs<<std::endl;
    std::cout<<"| 1st-Move Cutoff |   "<<firstMoveCutoffRate<<"%"<<std::endl;
    std::cout<<"___________________________________"<<std::endl;

    return bestMove;
}

int quiescence_search(BitBoard& B, int alpha, int beta, SearchStats& stats){
    ++stats.qnodes;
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

        int score = -quiescence_search(B, -beta,-alpha, stats);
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
