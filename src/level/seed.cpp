#include "seed.h"

std::uint32_t Seed::Mix(std::uint32_t value) {
	value += 0x9e3779b9u;
	value = (value ^ (value >> 16)) * 0x21f0aaadu;
	value = (value ^ (value >> 15)) * 0x735a2d97u;
	return value ^ (value >> 15);
}

std::uint32_t Seed::ForStage(std::uint32_t game_seed, int stage_index) {
	std::uint32_t index = static_cast<std::uint32_t>(stage_index);
	return Mix(game_seed ^ Mix(index + 0x85ebca6bu));
}

std::uint32_t Seed::ForSpawns(std::uint32_t stage_seed) {
	return Mix(stage_seed ^ 0x27d4eb2fu);
}
