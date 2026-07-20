#pragma once
#include <thread>
#include <atomic>
#include <chrono>
#include "bitboard.h"
#include "transpositionTable.h"

#define MAX_PLY 255

// One worker in the pool: owns a private copy of the root board and runs its own
// iterative-deepening search. Only the transposition table (in SharedState) is
// shared between workers - everything else here is thread-local.
struct SearchThread {
    BitBoard board;
    uint64_t nodes{0};            // thread-local node count (no cross-thread contention)
    uint8_t  id{0};
    int      completedDepth{0};   // deepest fully-searched iteration this worker finished
    int      bestScore{0};
    uint16_t bestMove{0};
    std::thread native_thread;
};

// Shared across all workers. The TT is a reference (owned by the caller, e.g.
// Engine) so it persists across moves. Only the read-mostly stop flag is shared -
// node counts are kept thread-local (see SearchThread::nodes) to avoid a hot
// atomic on the per-node path. Lock-free correctness comes from
// TranspositionTable's XOR'd key/data scheme, not from any mutex here.
struct SharedState {
    TranspositionTable& tt;
    std::atomic<bool>   stop{false};
    int                 maxDepth{MAX_PLY};

    explicit SharedState(TranspositionTable& t) : tt(t) {}
};

// Parallel (Lazy SMP) search entry point. numThreads = 0 -> hardware_concurrency().
// Mirrors best_move()'s contract: searches at least minDepth, then keeps going until
// maxTimeMs elapses, and returns the best move found.
uint16_t best_move_smp(BitBoard& B, TranspositionTable& tt,
                       int minDepth = 4, int maxTimeMs = 5000, int numThreads = 0);
