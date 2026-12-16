#ifndef GAME_GAME_SNAPSHOT_H_
#define GAME_GAME_SNAPSHOT_H_

#include <cstdint>
#include <string>

#include "game/game_mode.h"
#include "level/level_config.h"
#include "world/world_snapshot.h"

struct GameSnapshot {
	GameMode mode = GameMode::kFixed;
	std::uint32_t game_seed = 0;
	int stage_index = 0;
	int stage_count = 0;
	std::string random_state;
	LevelConfig level;
	WorldSnapshot world;
};

#endif
