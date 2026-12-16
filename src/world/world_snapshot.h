#ifndef WORLD_WORLD_SNAPSHOT_H_
#define WORLD_WORLD_SNAPSHOT_H_

#include <string>
#include <vector>

#include "statuses/status_snapshot.h"
#include "types/types.h"

enum class EntityKind {
	kPlayer,
	kRobot,
	kFactory,
	kCount
};

struct AbilitySnapshot {
	AbilityType type = AbilityType::kCount;
	int level = 0;
};

struct CellSnapshot {
	Coordinate position = {0, 0};
	bool passable = true;
	int move_cost = 0;
	std::vector<StatusType> statuses;
};

struct EntitySnapshot {
	EntityKind kind = EntityKind::kRobot;
	Coordinate position = {0, 0};
	bool is_enemy = true;
	int level = 0;
	int hp = 0;
	int energy = 0;
	int exp = 0;
	int move_points = 0;
	int ability_points = 0;
	std::vector<AbilitySnapshot> abilities;
	std::vector<StatusSnapshot> statuses;
	int turns_before_spawn = 0;
	bool map_hidden = true;
	std::vector<std::vector<bool>> explored;
};

struct WorldSnapshot {
	std::string stage_name;
	int width = 1;
	int height = 1;
	std::vector<CellSnapshot> cells;
	std::vector<EntitySnapshot> entities;
	int turn_counter = 0;
	bool frozen = false;
	bool game_over = false;
};

#endif
