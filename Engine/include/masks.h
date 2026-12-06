/*
    keep this not dependent on any other project library
*/

#pragma once
#include <cstdint>
#include <cstdlib>

const uint64_t ALL = 0xffffffffffffffff;

const uint64_t KEEP_FILE[8]{
    0x0101010101010101,
    0x0202020202020202,
    0x0404040404040404,
    0x0808080808080808,
    0x1010101010101010,
    0x2020202020202020,
    0x4040404040404040,
    0x8080808080808080
};

const uint64_t KEEP_RANK[8]{
    0x00000000000000ff,
    0x000000000000ff00,
    0x0000000000ff0000,
    0x00000000ff000000,
    0x000000ff00000000,
    0x0000ff0000000000,
    0x00ff000000000000,
    0xff00000000000000
};

const uint64_t ERASE_FILE[8] = {
    0xfefefefefefefefe,
    0xfdfdfdfdfdfdfdfd,
    0xfbfbfbfbfbfbfbfb,
    0xf7f7f7f7f7f7f7f7,
    0xefefefefefefefef,
    0xdfdfdfdfdfdfdfdf,
    0xbfbfbfbfbfbfbfbf,
    0x7f7f7f7f7f7f7f7f
};

const uint64_t ERASE_RANK[8] = {
    0xffffffffffffff00,
    0xffffffffffff00ff,
    0xffffffffff00ffff,
    0xffffffff00ffffff,
    0xffffff00ffffffff,
    0xffff00ffffffffff,
    0xff00ffffffffffff,
    0x00ffffffffffffff
};


//Important move making/generation related masks 
const uint64_t KING_SIDE_CASTLE_NOT_POSSIBLE = 0x0000000000000060;
const uint64_t QUEEN_SIDE_CASTLE_NOT_POSSIBLE = 0x000000000000000e;
const uint16_t from_mask = 0xfc00;
const uint16_t to_mask = 0x03f0;
const uint16_t flag_mask = 0x000f;
const uint8_t Q = 0x08;
const uint8_t K = 0x04;
const uint8_t q = 0x02;
const uint8_t k = 0x01;

// TT entry related masks
const uint64_t move_mask = 0xFFFFULL << 48;
const uint64_t score_mask = 0xFFFFULL << 32;
const uint64_t depth_mask = 0xFFULL<<24;
const uint64_t bound_mask = 0x3ULL << 22;
const uint64_t valid_mask = 0x1ULL << 21;
const uint64_t active_mask = 0x1ULL << 20;