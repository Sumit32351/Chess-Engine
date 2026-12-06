#pragma once
#include <cstdint>
#include <cstdlib>
#include <string>

class MoveList{
private:
    uint16_t m_moves[256];
    uint8_t m_count{};

public:
    static constexpr int MAX_MOVES = 256;

    MoveList();
    
    void push_back(uint16_t move);

    int size() const;
    
    void clear();

    uint16_t operator[](int index) const;

    uint16_t& operator[](int index);

    
    uint16_t* begin();

    uint16_t* end();

    const uint16_t* begin() const;

    const uint16_t* end() const;

    bool containsMove(uint16_t move) const;

    // notice containsMove must be used before this
    uint16_t findMove(uint16_t move) const;

    bool containsUnflaggedMove(uint16_t move) const;

    // notice containsUnflaggedMove must be used before this
    uint16_t findUnflaggedMove(uint16_t move) const;
    
};

// packed move -> UCI long algebraic ("e2e4", "e7e8q"), "0000" for the null move
std::string move_to_uci(uint16_t move);
