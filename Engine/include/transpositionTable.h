#pragma once
#include <cstdint>
#include <masks.h>
#include <vector>

enum class TTBound : uint8_t { EXACT, LOWER_BOUND, UPPER_BOUND };

//data = move << 48 | score << 32 | depth << 24 | 


struct TTEntry {
    uint64_t key = 0;
    uint64_t data = 0;   


    // Dont delete this kept for reference
    // uint16_t move = 0;          
    // int16_t score = 0;         // mate-adjusted for storage, ply-independent
    // uint8_t depth = 0;     
    // TTBound bound = TTBound::EXACT;
    // bool valid = false;     // distinguishes an empty slot from a real key==0


    uint16_t move() const {
        return (data& move_mask) >> 48;
    }

    uint16_t score() const {
        return (data & score_mask) >> 32;
    }

    uint64_t depth() const {
        return (data & depth_mask) >> 24;
    }

    uint64_t bound() const {
        return (data & bound_mask) >> 22;
    }

    bool valid() const {
        return static_cast<bool> ((data & valid_mask) >> 21);
    }

    void set_tt_data(uint64_t zobrist_key, uint64_t move, uint64_t score, uint64_t depth, uint64_t bound) {
        data = (move << 48) | (score << 32) | (depth << 24) | (bound << 22) | (1 <<21);
        key = zobrist_key ^ data;
    }
};


class TranspositionTable {
private:

    std::vector<TTEntry> table;
    uint64_t mask;
    

public:

    explicit TranspositionTable(size_t sizeMB = 64);

    const TTEntry* probe(uint64_t zobrist_key) const;
    void store(uint64_t key, uint64_t move, uint64_t score, uint64_t depth, uint64_t bound );
    void clear();

};

int scoreToTT(int score, int ply);

int scoreFromTT(int score, int ply);