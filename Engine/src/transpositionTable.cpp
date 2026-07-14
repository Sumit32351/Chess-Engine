#include "transpositionTable.h"
#include <algorithm>

static size_t nextPow2(size_t n){
    size_t p = 1;
    while(p < n) p <<= 1;
    return p;
}

TranspositionTable::TranspositionTable(size_t sizeMB){
    size_t bytes = sizeMB * 1024ULL * 1024ULL;
    size_t entries = nextPow2(bytes / sizeof(TTEntry));
    table.assign(entries, TTEntry{});
    mask = entries - 1;
}

const TTEntry* TranspositionTable::probe(uint64_t key) const {
    const TTEntry& e = table[key & mask];
    return (e.valid && e.key == key) ? &e : nullptr;
}

void TranspositionTable::store(uint64_t key, uint8_t depth, int16_t score, TTBound bound, uint16_t move){
    TTEntry& e = table[key & mask];

    // Depth-preferred replacement: keep a deeper same-position entry, but
    // always evict on an empty slot or a different position (hash collision).
    if(e.valid && e.key == key && e.depth > depth)
        return;

    e.key = key;
    e.move = move;
    e.score = score;
    e.depth = depth;
    e.bound = bound;
    e.valid = true;
}

void TranspositionTable::clear(){
    std::fill(table.begin(), table.end(), TTEntry{});
}
