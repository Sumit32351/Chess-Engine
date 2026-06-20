#pragma once
#include <vector>

extern uint64_t generate_bitboard_from_position(std::vector<uint64_t>& positions, uint64_t mask);
extern uint64_t generate_groundtruth_rook_attack_mask(uint64_t occupancy_mask, uint64_t rook);
extern uint64_t generate_groundtruth_bishop_attack_mask(uint64_t occupancy_mask, uint64_t bishop);
extern uint64_t random_magic();