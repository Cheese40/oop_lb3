#include "save/save_validator.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "abilities/abilities_config.h"
#include "abilities/ability_factory.h"
#include "entities/factory.h"
#include "entities/factory_config.h"
#include "entities/robot.h"
#include "entities/robot_config.h"
#include "game/game_factory_config.h"
#include "game/game_mode.h"
#include "game_grid/game_grid_config.h"
#include "level/stage_validator.h"
#include "save/save_config.h"
#include "save/save_data.h"
#include "statuses/status_factory.h"
#include "types/random.h"

namespace {
bool Fail(std::string& error, const std::string& path,
		  const std::string& message) {
	error = path.empty() ? message : path + ": " + message;
	return false;
}

bool IsInside(Coordinate pos, int width, int height) {
	return pos.x >= 0 && pos.y >= 0 && pos.x < width && pos.y < height;
}

int EntitySize(EntityKind kind) {
	return kind == EntityKind::kFactory ? factory_config::kSize : 1;
}

bool IsAllowedAbility(AbilityType type, EntityKind kind) {
	if (kind == EntityKind::kPlayer)
		return std::find(ability_sets::kPlayerAbilities.begin(),
						 ability_sets::kPlayerAbilities.end(),
						 type) != ability_sets::kPlayerAbilities.end();
	if (kind == EntityKind::kRobot)
		return std::find(ability_sets::kNpcAbilities.begin(),
						 ability_sets::kNpcAbilities.end(),
						 type) != ability_sets::kNpcAbilities.end();
	return false;
}

bool ValidateAbilities(const EntitySnapshot& entity, const std::string& path,
					   std::string& error) {
	for (std::size_t i = 0; i < entity.abilities.size(); ++i) {
		const AbilitySnapshot& ability = entity.abilities[i];
		const std::string ability_path =
			path + ".abilities[" + std::to_string(i) + "]";
		if (ability.type == AbilityType::kCount)
			return Fail(error, ability_path + ".type", "unknown ability type");
		int max_level = AbilityFactory::MaxLevel(ability.type);
		if (ability.level < 0 || ability.level > max_level)
			return Fail(error, ability_path + ".level", "is out of range");
		if (!IsAllowedAbility(ability.type, entity.kind))
			return Fail(error, ability_path + ".type",
						"is not allowed for this entity");
		for (std::size_t j = 0; j < i; ++j)
			if (entity.abilities[j].type == ability.type)
				return Fail(error, ability_path + ".type",
							"must not be repeated");
	}
	return true;
}

bool ValidateStatuses(const EntitySnapshot& entity, int max_hp,
					  const std::string& path, std::string& error) {
	for (std::size_t i = 0; i < entity.statuses.size(); ++i) {
		const StatusSnapshot& status = entity.statuses[i];
		const std::string status_path =
			path + ".statuses[" + std::to_string(i) + "]";
		if (status.type == StatusType::kCount)
			return Fail(error, status_path + ".type", "unknown status type");
		if (!StatusFactory::FromSnapshot(status, max_hp))
			return Fail(error, status_path, "is invalid");
		for (std::size_t j = 0; j < i; ++j)
			if (entity.statuses[j].type == status.type)
				return Fail(error, status_path + ".type",
							"must not be repeated");
	}
	return true;
}

bool ValidateEntity(const EntitySnapshot& entity, const WorldSnapshot& world,
					const std::vector<const CellSnapshot*>& cell_grid,
					const std::string& path, std::vector<bool>& occupied,
					bool& has_player, std::string& error) {
	if (entity.kind == EntityKind::kCount)
		return Fail(error, path + ".kind", "unknown entity kind");

	const int size = EntitySize(entity.kind);
	if (!IsInside(entity.position, world.width, world.height) ||
		!IsInside(entity.position.Shifted(size - 1, size - 1), world.width,
				  world.height))
		return Fail(error, path + ".position", "is outside the field");

	for (int dy = 0; dy < size; ++dy) {
		for (int dx = 0; dx < size; ++dx) {
			Coordinate pos = entity.position.Shifted(dx, dy);
			std::size_t index = static_cast<std::size_t>(pos.y) *
									static_cast<std::size_t>(world.width) +
								static_cast<std::size_t>(pos.x);
			const CellSnapshot* cell = cell_grid[index];
			if (cell == nullptr || !cell->passable)
				return Fail(error, path + ".position",
							"is on an impassable cell");
			if (occupied[index])
				return Fail(error, path + ".position",
							"overlaps another entity");
			occupied[index] = true;
		}
	}

	int max_level = entity.kind == EntityKind::kFactory ? Factory::kMaxLevel
														: Robot::kMaxLevel;
	if (entity.level < 0 || entity.level > max_level)
		return Fail(error, path + ".level", "is out of range");

	int max_hp = entity.kind == EntityKind::kFactory
					 ? Factory::MaxHpForLevel(entity.level)
					 : Robot::MaxHpForLevel(entity.level);
	if (entity.hp <= 0 || entity.hp > max_hp)
		return Fail(error, path + ".hp", "is out of range");

	if (entity.kind == EntityKind::kFactory) {
		if (!entity.abilities.empty())
			return Fail(error, path + ".abilities", "must be empty");
		if (!entity.statuses.empty())
			return Fail(error, path + ".statuses", "must be empty");
		if (entity.turns_before_spawn < 0 ||
			entity.turns_before_spawn > factory_config::kBaseTurnForSpawn)
			return Fail(error, path + ".turns_before_spawn", "is out of range");
		return true;
	}

	if (entity.energy < 0 || entity.energy > robot_config::kBaseEnergy)
		return Fail(error, path + ".energy", "is out of range");
	if (entity.move_points < 0 ||
		entity.move_points > robot_config::kBaseMovePoints)
		return Fail(error, path + ".move_points", "is out of range");
	if (entity.exp < 0 || entity.exp >= Robot::MaxExpForLevel(entity.level))
		return Fail(error, path + ".exp", "is out of range");
	if (entity.ability_points < 0)
		return Fail(error, path + ".ability_points", "must not be negative");

	if (!ValidateAbilities(entity, path, error))
		return false;
	if (!ValidateStatuses(entity, max_hp, path, error))
		return false;

	if (entity.kind == EntityKind::kPlayer) {
		if (entity.is_enemy)
			return Fail(error, path + ".is_enemy", "must be false");
		if (has_player)
			return Fail(error, path, "duplicate player");
		has_player = true;

		if (static_cast<int>(entity.explored.size()) != world.height)
			return Fail(error, path + ".explored", "has wrong number of rows");
		for (const std::vector<bool>& row : entity.explored)
			if (static_cast<int>(row.size()) != world.width)
				return Fail(error, path + ".explored", "has wrong row width");
		return true;
	}

	if (!entity.explored.empty())
		return Fail(error, path + ".explored", "must be empty");
	return true;
}

bool ValidateWorld(const WorldSnapshot& world, const std::string& path,
				   std::string& error) {
	if (world.width < game_grid_config::kMinWidth ||
		world.width > game_grid_config::kMaxWidth)
		return Fail(error, path + ".width", "is out of range");
	if (world.height < game_grid_config::kMinHeight ||
		world.height > game_grid_config::kMaxHeight)
		return Fail(error, path + ".height", "is out of range");
	if (world.turn_counter < 0)
		return Fail(error, path + ".turn_counter", "must not be negative");
	if (world.game_over)
		return Fail(error, path + ".game_over", "must be false");

	std::size_t cell_count = static_cast<std::size_t>(world.width) *
							 static_cast<std::size_t>(world.height);
	if (world.cells.size() != cell_count)
		return Fail(error, path + ".cells",
					"must contain exactly width * height entries");

	std::vector<bool> seen(cell_count, false);
	std::vector<const CellSnapshot*> cell_grid(cell_count, nullptr);
	for (std::size_t i = 0; i < world.cells.size(); ++i) {
		const CellSnapshot& cell = world.cells[i];
		const std::string cell_path =
			path + ".cells[" + std::to_string(i) + "]";
		if (!IsInside(cell.position, world.width, world.height))
			return Fail(error, cell_path + ".position", "is outside the field");
		std::size_t index = static_cast<std::size_t>(cell.position.y) *
								static_cast<std::size_t>(world.width) +
							static_cast<std::size_t>(cell.position.x);
		if (seen[index])
			return Fail(error, cell_path + ".position", "is repeated");
		seen[index] = true;
		cell_grid[index] = &cell;

		if (cell.move_cost < 0)
			return Fail(error, cell_path + ".move_cost",
						"must not be negative");
		if (cell.statuses.size() >
			static_cast<std::size_t>(game_grid_config::kMaxStatusesOnCell))
			return Fail(error, cell_path + ".statuses", "has too many items");
		for (StatusType type : cell.statuses)
			if (type == StatusType::kCount)
				return Fail(error, cell_path + ".statuses",
							"contains an unknown status type");
	}

	std::vector<bool> occupied(cell_count, false);
	bool has_player = false;
	for (std::size_t i = 0; i < world.entities.size(); ++i) {
		const std::string entity_path =
			path + ".entities[" + std::to_string(i) + "]";
		if (!ValidateEntity(world.entities[i], world, cell_grid, entity_path,
							occupied, has_player, error))
			return false;
	}
	if (!has_player)
		return Fail(error, path + ".entities", "must contain a player");
	return true;
}

bool ValidateGame(const GameSnapshot& game, const std::string& path,
				  std::string& error) {
	if (game.mode == GameMode::kCount)
		return Fail(error, path + ".mode", "unknown game mode");
	if (game.stage_index < 0)
		return Fail(error, path + ".stage_index", "must not be negative");

	Random random(0);
	if (!random.LoadState(game.random_state))
		return Fail(error, path + ".random_state", "is invalid");

	switch (game.mode) {
		case GameMode::kFixed:
			if (game.level.stages.empty())
				return Fail(error, path + ".level.stages", "must not be empty");
			if (game.stage_count != static_cast<int>(game.level.stages.size()))
				return Fail(error, path + ".stage_count",
							"does not match the level size");
			if (game.stage_index >= game.stage_count)
				return Fail(error, path + ".stage_index", "is out of range");
			for (std::size_t i = 0; i < game.level.stages.size(); ++i) {
				std::string stage_error;
				if (!StageValidator::Validate(game.level.stages[i],
											  stage_error))
					return Fail(
						error,
						path + ".level.stages[" + std::to_string(i) + "]",
						stage_error);
			}
			break;
		case GameMode::kRandom:
			if (!game.level.stages.empty())
				return Fail(error, path + ".level.stages",
							"must be empty for random mode");
			if (game.stage_count != game_factory_config::kRandomStageCount)
				return Fail(error, path + ".stage_count",
							"does not match random stage count");
			if (game.stage_index >= game.stage_count)
				return Fail(error, path + ".stage_index", "is out of range");
			break;
		case GameMode::kEndless:
			if (!game.level.stages.empty())
				return Fail(error, path + ".level.stages",
							"must be empty for endless mode");
			if (game.stage_count != -1)
				return Fail(error, path + ".stage_count", "must be -1");
			break;
		case GameMode::kCount:
			return false;
	}

	return ValidateWorld(game.world, path + ".world", error);
}
}  // namespace

bool SaveValidator::Validate(const SaveData& data, std::string& error) {
	if (data.version != save_config::kVersion) {
		error = "version: unsupported save version";
		return false;
	}
	if (data.saved_at.empty()) {
		error = "saved_at: must not be empty";
		return false;
	}
	return ValidateGame(data.game, "game", error);
}
