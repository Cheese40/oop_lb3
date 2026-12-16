#ifndef LEVEL_SEED_H_
#define LEVEL_SEED_H_

#include <cstdint>

class Seed {
private:
	static std::uint32_t Mix(std::uint32_t value);

public:
	static std::uint32_t ForStage(std::uint32_t game_seed, int stage_index);
	static std::uint32_t ForSpawns(std::uint32_t stage_seed);
};

#endif
