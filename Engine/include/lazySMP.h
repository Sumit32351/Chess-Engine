#pragma once
#include <cstdint>
#include <thread>
#include <atomic>
#include <chrono>

#include <bitboard.h>
#include <transpositionTable.h>

#define MAX_PLY 255

extern std::atomic<bool> stop;

// One worker in the pool: owns a private copy of the root board and runs its own
// iterative-deepening search. Only the transposition table (in SharedState) is
// shared between workers - everything else here is thread-local.
struct SearchThread {
    BitBoard board;
    uint64_t nodes{0};            // thread-local node count (no cross-thread contention)
    uint8_t  id{0};
    int completedDepth{0};   // deepest fully-searched iteration this worker finished
    int bestScore{0};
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
    std::atomic<bool>& stop; // reference to the global `stop` so UCI can signal an in-flight search
    size_t maxDepth;

    explicit SharedState(TranspositionTable& t, size_t depth, std::atomic<bool>& stopFlag)
        : tt(t), stop(stopFlag), maxDepth(depth) {}

};


// Stand-in for "no time limit" (UCI `go depth n` / `go nodes n`). Large enough to
// never be reached, small enough that start + this can't overflow a time_point.
constexpr size_t NO_TIME_LIMIT = 1000ULL * 60 * 60 * 24;   // one day in ms

// Parallel (Lazy SMP) search entry point. numThreads = 0 -> hardware_concurrency().
// Both limits are live at once and whichever is hit first ends the search: it
// deepens until maxDepth is completed or maxTimeMs elapses. Every iteration is
// time-limited, so the deadline is honoured even at depth 1 - a partially
// searched iteration is discarded and the last completed one is returned.
// softTimeMs (0 = same as maxTimeMs) is a softer limit: once it has elapsed no
// new iteration is started, since that iteration would rarely finish in time.
uint16_t best_move_smp(BitBoard& B, TranspositionTable& tt, 
    size_t maxTimeMs = 5000, size_t maxDepth = MAX_PLY, size_t numThreads = 0, size_t softTimeMs = 0);
