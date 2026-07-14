#pragma once
#include <cstdint>
#include <vector>

enum class TTBound : uint8_t { EXACT, LOWER_BOUND, UPPER_BOUND };

struct TTEntry {
    uint64_t key = 0;
    uint16_t move = 0;          // packed move format (masks.h), 0 = none
    int16_t  score = 0;         // mate-adjusted for storage, ply-independent
    uint8_t  depth = 0;
    TTBound  bound = TTBound::EXACT;
    bool     valid = false;     // distinguishes an empty slot from a real key==0
};

class TranspositionTable {
public:
    explicit TranspositionTable(size_t sizeMB = 64);

    const TTEntry* probe(uint64_t key) const;
    void store(uint64_t key, uint8_t depth, int16_t score, TTBound bound, uint16_t move);
    void clear();

private:
    std::vector<TTEntry> table;
    uint64_t mask;
};
