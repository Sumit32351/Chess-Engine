#pragma once
#include <cstdint>
#include <cstdlib>
#include <vector>

uint64_t generate_bitboard_from_position(std::vector<uint8_t>& positions, uint64_t mask);
uint64_t generate_groundtruth_rook_attack_mask(uint64_t occupancy_mask, uint64_t rook);
uint64_t generate_groundtruth_bishop_attack_mask(uint64_t occupancy_mask, uint64_t bishop);
uint64_t random_magic();