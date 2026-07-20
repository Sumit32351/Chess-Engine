#include "transpositionTable.h"
#include <algorithm>

constexpr int MATE = 32000;

static size_t nextPow2(size_t n){
    size_t p = 1;
    while(p < n) p <<= 1;
    return p;
}

TranspositionTable::TranspositionTable(size_t sizeMB){
    size_t bytes = sizeMB*1024ULL*1024ULL;
    size_t entries = nextPow2(bytes / sizeof(TTEntry));
    table.assign(entries, TTEntry{});
    mask = entries - 1;
}

const TTEntry* TranspositionTable::probe(uint64_t zobrist_key) const {

    const TTEntry& e = table[zobrist_key & mask];

    return (e.valid() && (e.key ^ e.data) == zobrist_key ) ? &e : nullptr;

}


void TranspositionTable::store(uint64_t zobrist_key, uint64_t move, uint64_t score, uint64_t depth, uint64_t bound ){

    TTEntry& e = table[zobrist_key & mask];

    // Depth-preferred replacement: keep a deeper same-position entry, but
    // always evict on an empty slot or a different position (hash collision).
    if(e.valid() && (e.key ^ e.data) == zobrist_key && e.depth() > depth)
        return;

    e.set_tt_data(zobrist_key , move, score, depth, bound);
}

void TranspositionTable::clear(){
    std::fill(table.begin(), table.end(), TTEntry{});
}

int scoreToTT(int score, int ply){
    if(score >= MATE - 1000) return score + ply;
    if(score <= -MATE + 1000) return score - ply;
    return score;
}

int scoreFromTT(int score, int ply){
    if(score >= MATE - 1000) return score - ply;
    if(score <= -MATE + 1000) return score + ply;
    return score;
};