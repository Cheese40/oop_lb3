#ifndef LEVEL_STAGE_CONFIG_H_
#define LEVEL_STAGE_CONFIG_H_

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "entities/factory_config.h"
#include "game_grid/game_grid_config.h"
#include "types/types.h"

namespace stage_defaults {
constexpr int kWidth = 20;
constexpr int kHeight = 15;
constexpr int kMoveCost = 5;
}  // namespace stage_defaults

struct GridConfig {
	int impassable_chance = game_grid_config::kImpassableCellChance;
	int min_move_cost = game_grid_config::kMinMoveCost;
	int max_move_cost = game_grid_config::kMaxMoveCost;
	int status_percent = game_grid_config::kStatusTargetPercent;
};

struct CellConfig {
	Coordinate position = {0, 0};
	std::optional<bool> passable;
	std::optional<int> move_cost;
	std::vector<StatusType> statuses;
};

struct GeneratedTerrain {
	std::uint32_t seed = 0;
	GridConfig grid;
	std::vector<CellConfig> cells;
};

struct ExplicitTerrain {
	bool default_passable = true;
	int default_move_cost = stage_defaults::kMoveCost;
	std::vector<CellConfig> cells;
};

using Terrain = std::variant<GeneratedTerrain, ExplicitTerrain>;

enum class SpawnType {
	kEnemy,
	kAlly,
	kEnemyFactory,
	kAllyFactory
};

inline int SpawnSize(SpawnType type) {
	if (type == SpawnType::kEnemyFactory || type == SpawnType::kAllyFactory)
		return factory_config::kSize;
	return 1;
}

struct StageSpawn {
	SpawnType type = SpawnType::kEnemy;
	Coordinate position = {0, 0};
	int level = 0;

	int size() const { return SpawnSize(type); }
};

struct StageConfig {
	std::string name;
	int width = stage_defaults::kWidth;
	int height = stage_defaults::kHeight;
	Coordinate player_position = {0, 0};
	Terrain terrain = ExplicitTerrain{};
	std::vector<StageSpawn> spawns;
};

#endif