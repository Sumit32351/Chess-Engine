#include "lazySMP.h"
#include "moveGenerator.h"
#include "moveEvaluation.h"
#include "bitboard.h"
#include "masks.h"

#include <algorithm>
#include <climits>
#include <chrono>
#include <iostream>
#include <vector>
#include <memory>

namespace {

constexpr int MATE = 32000;
constexpr int INF = 1000000000;

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;


struct MvvLvaLess {
    const BitBoard& B;
    bool operator()(const uint16_t& a, const uint16_t& b) const {
        uint64_t attacker1 = B.board[(a & from_mask) >> 10];
        uint64_t victim1 = (static_cast<Flag>(a & flag_mask) == EN_PASSANT) ? PAWN : B.board[(a & to_mask) >> 4];
        uint64_t attacker2 = B.board[(b & from_mask) >> 10];
        uint64_t victim2 = (static_cast<Flag>(b & flag_mask) == EN_PASSANT) ? PAWN : B.board[(b & to_mask) >> 4];


        int p1 = 0, p2 = 0;
        if(B.isCapture(a))p1 = moveOrder[attacker1][victim1];
        if(B.isCapture(b))p2 = moveOrder[attacker2][victim2];
        return p1 > p2;
    }
};

int quiescenceSMP(BitBoard& board, int alpha, int beta, SharedState& shared, uint64_t& nodes){
    ++nodes;

    int stand_pat = evaluate(board);
    if(stand_pat >= beta)
        return beta;
    if(stand_pat > alpha)
        alpha = stand_pat;

    MoveList captures;
    generateCaptures(board, captures);
    std::sort(captures.begin(), captures.end(), MvvLvaLess{board});

    for(const uint16_t& move : captures){
        if(!board.MakeMove(move))
            continue;

        int score = -quiescenceSMP(board, -beta, -alpha, shared, nodes);
        board.UnMakeMove(move);

        if(score >= beta)
            return beta;

        alpha = std::max(alpha, score);
    }

    return alpha;
}

//negamax with SMP
int negamaxSMP(BitBoard& board, int depth, int alpha, int beta, int ply, SharedState& shared, TimePoint deadline, uint64_t& nodes){
    if(shared.stop.load(std::memory_order_relaxed))
        return 0;

    // Clock check is relatively expensive, so only every 4096 nodes. 
    //Counting is thread-local; 
    // only the shared stop flag is touched, and only on timeout.

    if((++nodes & 4095) == 0 && Clock::now() >= deadline){
        shared.stop.store(true, std::memory_order_relaxed);
        return 0;
    }

    int alphaOrig = alpha;
    uint16_t ttMove = 0;

    if(const TTEntry* entry = shared.tt.probe(board.zobrist_key)){
        ttMove = entry->move();

        if(entry->depth() >= static_cast<uint64_t>(depth)){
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
        return quiescenceSMP(board, alpha, beta, shared, nodes);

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

    for(int i = 0; i < list.size(); ++i){
        if(!board.MakeMove(list[i]))
            continue;

        foundLegalMove = true;

        int score = -negamaxSMP(board, depth - 1, -beta, -alpha, ply + 1, shared, deadline, nodes);
        board.UnMakeMove(list[i]);

        // The subtree we just returned from was abandoned mid-search - its score
        // isn't trustworthy, so unwind with whatever this node had before it.
        if(shared.stop.load(std::memory_order_relaxed))
            return best;

        if(score > best){
            best = score;
            bestMoveHere = list[i];
        }
        alpha = std::max(alpha, best);
        if(alpha >= beta)
            break;
    }

    // No legal moves: checkmate (mate score, ply-relative) or stalemate.
    if(!foundLegalMove){
        if(board.is_square_attacked(static_cast<Square>(__builtin_ctzll(board.bitboards[board.turn][KING])), board.turn))
            return -MATE + ply;
        return 0;
    }

    TTBound bound = (best <= alphaOrig) ? TTBound::UPPER_BOUND
                  : (best >= beta) ? TTBound::LOWER_BOUND : TTBound::EXACT;

    shared.tt.store(board.zobrist_key, bestMoveHere,
                static_cast<uint16_t>(static_cast<int16_t>(scoreToTT(best, ply))), static_cast<uint64_t>(depth),
                static_cast<uint64_t>(bound));

    return best;
}

//One worker's iterative-deepening loop over its private board copy
void workerLoop(SearchThread& t, SharedState& shared, int minDepth, TimePoint deadline){

    MoveList list;
    GenerateMoves(t.board, list);
    std::sort(list.begin(), list.end(), MvvLvaLess{t.board});

    if(list.size() > 0)
        t.bestMove = list[0];

    for(int depth = 1; depth <= shared.maxDepth; ++depth){
        if(shared.stop.load(std::memory_order_relaxed))
            break;

        bool timeLimited = depth > minDepth;
        if(timeLimited && Clock::now() >= deadline)
            break;

        TimePoint effectiveDeadline = timeLimited ? deadline : TimePoint::max();

        int alpha = -INF;
        int beta  = INF;
        int bestScore = -INF;
        int bestIndex = -1;

        for(int i = 0; i < list.size(); ++i){
            if(!t.board.MakeMove(list[i]))
                continue;

            int score = -negamaxSMP(t.board, depth - 1, -beta, -alpha, 1, shared, effectiveDeadline, t.nodes);
            t.board.UnMakeMove(list[i]);

            if(shared.stop.load(std::memory_order_relaxed))
                break;

            if(score > bestScore){
                bestScore = score;
                bestIndex = i;
            }
            alpha = std::max(alpha, bestScore);
        }

        // Partial iteration: its ordering across root moves isn't a fair
        // comparison, so don't commit it - keep the previous depth's result.
        if(shared.stop.load(std::memory_order_relaxed))
            break;

        if(bestIndex >= 0){
            t.bestMove = list[bestIndex];
            t.bestScore = bestScore;
            t.completedDepth = depth;
            // Search the best move first next iteration - drives deeper pruning.
            std::swap(list[0], list[bestIndex]);
        }
    }
}

} // namespace

uint16_t best_move_smp(BitBoard& B, TranspositionTable& tt, int minDepth, int maxTimeMs, int numThreads){

    auto start = Clock::now();
    SharedState shared(tt);
    shared.stop.store(false, std::memory_order_relaxed);

    TimePoint deadline = start + std::chrono::milliseconds(maxTimeMs);

    unsigned hw = std::thread::hardware_concurrency();
    unsigned workers = numThreads > 0 ? static_cast<unsigned>(numThreads) : std::max(1u, hw);

    std::vector<std::unique_ptr<SearchThread>> pool;
    pool.reserve(workers);
    for(unsigned i = 0; i < workers; ++i){
        auto w = std::make_unique<SearchThread>();
        w->id = static_cast<uint8_t>(i);
        w->board = B;
        pool.push_back(std::move(w));
    }

    for(unsigned i = 0; i < workers; ++i){
        SearchThread* wp = pool[i].get();
        wp->native_thread = std::thread([wp, &shared, minDepth, deadline](){
            workerLoop(*wp, shared, minDepth, deadline);
        });
    }

    for(unsigned i = 0; i < workers; ++i)
        pool[i]->native_thread.join();

    // Pick the deepest fully-completed result across the pool (tie-break on score),
    // and total up the thread-local node counts for the NPS.
    SearchThread* winner = pool[0].get();
    uint64_t totalNodes = pool[0]->nodes;
    for(unsigned i = 1; i < workers; ++i){
        SearchThread* w = pool[i].get();
        totalNodes += w->nodes;
        if(w->completedDepth > winner->completedDepth ||
          (w->completedDepth == winner->completedDepth && w->bestScore > winner->bestScore))
            winner = w;
    }

    auto end = Clock::now();
    long long time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    uint64_t nps = time_ms > 0 ? totalNodes * 1000 / time_ms : totalNodes;

    std::cout<< "__________________________________" <<std::endl;
    std::cout<< "| Lazy SMP        |" << std::endl;
    std::cout<< "| Threads         |   " << workers <<std::endl;
    std::cout<< "| Depth Reached   |   " << winner->completedDepth <<std::endl;
    std::cout<< "| Best Score      |   " << winner->bestScore << std::endl;
    std::cout<< "| Time Taken      |   " << time_ms << std::endl;
    std::cout<< "| Total Nodes     |   " << totalNodes << std::endl;
    std::cout<< "| NPS             |   " << nps << std::endl;
    std::cout<< "___________________________________" <<std::endl;

    return winner->bestMove;
}
