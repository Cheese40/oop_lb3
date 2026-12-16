#include "stage_validator.h"

#include <algorithm>
#include <cstddef>
#include <variant>
#include <vector>

#include "entities/factory.h"
#include "entities/robot.h"
#include "game_grid/game_grid_config.h"
#include "level/stage_config.h"

namespace {
bool IsInside(Coordinate pos, int width, int height) {
	return pos.x >= 0 && pos.y >= 0 && pos.x < width && pos.y < height;
}
}  // namespace

bool StageValidator::Validate(const StageConfig& stage, std::string& error) {
	if (stage.width < game_grid_config::kMinWidth ||
		stage.width > game_grid_config::kMaxWidth ||
		stage.height < game_grid_config::kMinHeight ||
		stage.height > game_grid_config::kMaxHeight) {
		error = "width or height is out of range";
		return false;
	}

	if (!IsInside(stage.player_position, stage.width, stage.height)) {
		error = "player position is outside the field";
		return false;
	}

	bool is_explicit = std::holds_alternative<ExplicitTerrain>(stage.terrain);
	const std::vector<CellConfig>& cells =
		is_explicit ? std::get<ExplicitTerrain>(stage.terrain).cells
					: std::get<GeneratedTerrain>(stage.terrain).cells;
	for (const CellConfig& cell : cells)
		if (!IsInside(cell.position, stage.width, stage.height)) {
			error = "cell position is outside the field";
			return false;
		}

	std::vector<std::vector<bool>> passable(
		static_cast<std::size_t>(stage.height),
		std::vector<bool>(static_cast<std::size_t>(stage.width), true));

	if (is_explicit) {
		const ExplicitTerrain& terrain =
			std::get<ExplicitTerrain>(stage.terrain);
		for (std::vector<bool>& row : passable)
			std::fill(row.begin(), row.end(), terrain.default_passable);

		for (const CellConfig& cell : terrain.cells) {
			if (cell.passable.has_value())
				passable[static_cast<std::size_t>(cell.position.y)]
						[static_cast<std::size_t>(cell.position.x)] =
							*cell.passable;
		}

		bool player_passable =
			passable[static_cast<std::size_t>(stage.player_position.y)]
					[static_cast<std::size_t>(stage.player_position.x)];
		if (!player_passable) {
			error = "player is standing on an impassable cell";
			return false;
		}
	}

	std::vector<std::vector<bool>> taken(
		static_cast<std::size_t>(stage.height),
		std::vector<bool>(static_cast<std::size_t>(stage.width), false));
	taken[static_cast<std::size_t>(stage.player_position.y)]
		 [static_cast<std::size_t>(stage.player_position.x)] = true;

	for (const StageSpawn& spawn : stage.spawns) {
		int size = spawn.size();
		if (!IsInside(spawn.position, stage.width, stage.height) ||
			!IsInside(spawn.position.Shifted(size - 1, size - 1), stage.width,
					  stage.height)) {
			error = "spawn is outside the field";
			return false;
		}

		for (int dy = 0; dy < size; ++dy) {
			for (int dx = 0; dx < size; ++dx) {
				std::size_t x = static_cast<std::size_t>(spawn.position.x + dx);
				std::size_t y = static_cast<std::size_t>(spawn.position.y + dy);

				if (is_explicit && !passable[y][x]) {
					error = "spawn is on an impassable cell";
					return false;
				}
				if (taken[y][x]) {
					error = "spawns overlap";
					return false;
				}
				taken[y][x] = true;
			}
		}

		bool is_factory = spawn.type == SpawnType::kEnemyFactory ||
						  spawn.type == SpawnType::kAllyFactory;
		int max_level = is_factory ? Factory::kMaxLevel : Robot::kMaxLevel;
		if (spawn.level < 0 || spawn.level > max_level) {
			error = "entity level is out of range";
			return false;
		}
	}

	return true;
}
