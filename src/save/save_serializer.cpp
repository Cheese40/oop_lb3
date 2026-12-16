#include "save/save_serializer.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "abilities/ability_name.h"
#include "entities/factory_config.h"
#include "game/game_mode_name.h"
#include "game/igame.h"
#include "json/json_io.h"
#include "level/level_json.h"
#include "parser/coordinate_parser.h"
#include "statuses/status_type_name.h"
#include "world/world.h"

namespace {
using nlohmann::json;

using json_io::Fail;
using json_io::Field;
using json_io::ReadArray;
using json_io::ReadBool;
using json_io::ReadCoordinate;
using json_io::ReadInt;
using json_io::ReadObject;
using json_io::ReadString;
using json_io::ReadUInt32;

json StatusToJson(const StatusSnapshot& status) {
	json result;
	result["type"] = StatusTypeName::ToName(status.type);
	switch (status.type) {
		case StatusType::kSlowdown:
			result["turns_left"] = status.turns_left;
			break;
		case StatusType::kOverload:
			result["active"] = status.active;
			break;
		case StatusType::kBurning:
			result["turns_left"] = status.turns_left;
			result["damage_per_turn"] = status.damage_per_turn;
			break;
		case StatusType::kShield:
			result["remaining"] = status.remaining;
			break;
		case StatusType::kCount:
			break;
	}
	return result;
}

bool StatusFromJson(const json& source, const std::string& path,
					StatusSnapshot& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	std::string type_name;
	if (!ReadString(source, "type", path, true, type_name, error))
		return false;
	out.type = StatusTypeName::FromName(type_name);
	if (out.type == StatusType::kCount)
		return Fail(error, path + ".type", "unknown status type");

	switch (out.type) {
		case StatusType::kSlowdown:
			return ReadInt(source, "turns_left", path, true, out.turns_left,
						   error);
		case StatusType::kOverload:
			return ReadBool(source, "active", path, false, out.active, error);
		case StatusType::kBurning:
			if (!ReadInt(source, "turns_left", path, true, out.turns_left,
						 error))
				return false;
			return ReadInt(source, "damage_per_turn", path, true,
						   out.damage_per_turn, error);
		case StatusType::kShield:
			return ReadInt(source, "remaining", path, true, out.remaining,
						   error);
		case StatusType::kCount:
			return false;
	}
	return false;
}

json StatusesToJson(const std::vector<StatusSnapshot>& statuses) {
	json result = json::array();
	for (const StatusSnapshot& status : statuses)
		result.push_back(StatusToJson(status));
	return result;
}

bool StatusesFromJson(const json& source, const std::string& path,
					  std::vector<StatusSnapshot>& out, std::string& error) {
	if (!source.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t i = 0; i < source.size(); ++i) {
		StatusSnapshot status;
		if (!StatusFromJson(source[i], path + "[" + std::to_string(i) + "]",
							status, error))
			return false;
		out.push_back(std::move(status));
	}
	return true;
}

json AbilityToJson(const AbilitySnapshot& ability) {
	json result;
	result["type"] = AbilityName::Of(ability.type);
	result["level"] = ability.level;
	return result;
}

bool AbilityFromJson(const json& source, const std::string& path,
					 AbilitySnapshot& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	std::string type_name;
	if (!ReadString(source, "type", path, true, type_name, error))
		return false;
	out.type = AbilityName::FromString(type_name);
	if (out.type == AbilityType::kCount)
		return Fail(error, path + ".type", "unknown ability type");
	return ReadInt(source, "level", path, true, out.level, error);
}

json AbilitiesToJson(const std::vector<AbilitySnapshot>& abilities) {
	json result = json::array();
	for (const AbilitySnapshot& ability : abilities)
		result.push_back(AbilityToJson(ability));
	return result;
}

bool AbilitiesFromJson(const json& source, const std::string& path,
					   std::vector<AbilitySnapshot>& out, std::string& error) {
	if (!source.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t i = 0; i < source.size(); ++i) {
		AbilitySnapshot ability;
		if (!AbilityFromJson(source[i], path + "[" + std::to_string(i) + "]",
							 ability, error))
			return false;
		out.push_back(std::move(ability));
	}
	return true;
}

json CellStatusesToJson(const std::vector<StatusType>& statuses) {
	json result = json::array();
	for (StatusType type : statuses)
		result.push_back(StatusTypeName::ToName(type));
	return result;
}

json CellsToJson(const std::vector<CellSnapshot>& cells) {
	json result = json::array();
	for (const CellSnapshot& cell : cells) {
		json entry;
		entry["position"] = CoordinateParser::ToString(cell.position);
		entry["passable"] = cell.passable;
		entry["move_cost"] = cell.move_cost;
		if (!cell.statuses.empty())
			entry["statuses"] = CellStatusesToJson(cell.statuses);
		result.push_back(std::move(entry));
	}
	return result;
}

bool CellsFromJson(const json& source, const std::string& path,
				   std::vector<CellSnapshot>& out, std::string& error) {
	if (!source.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t i = 0; i < source.size(); ++i) {
		const std::string cell_path = path + "[" + std::to_string(i) + "]";
		if (!source[i].is_object())
			return Fail(error, cell_path, "must be an object");

		CellSnapshot cell;
		if (!ReadCoordinate(source[i], "position", cell_path, true,
							cell.position, error))
			return false;
		if (!ReadBool(source[i], "passable", cell_path, true, cell.passable,
					  error))
			return false;
		if (!ReadInt(source[i], "move_cost", cell_path, true, cell.move_cost,
					 error))
			return false;

		if (const json* statuses = Field(source[i], "statuses")) {
			if (!statuses->is_array())
				return Fail(error, cell_path + ".statuses", "must be an array");
			for (std::size_t j = 0; j < statuses->size(); ++j) {
				if (!(*statuses)[j].is_string())
					return Fail(
						error,
						cell_path + ".statuses[" + std::to_string(j) + "]",
						"must be a string");
				StatusType type =
					StatusTypeName::FromName((*statuses)[j].get<std::string>());
				if (type == StatusType::kCount)
					return Fail(
						error,
						cell_path + ".statuses[" + std::to_string(j) + "]",
						"unknown status type");
				cell.statuses.push_back(type);
			}
		}
		out.push_back(std::move(cell));
	}
	return true;
}

json ExploredToJson(const std::vector<std::vector<bool>>& explored) {
	json result = json::array();
	for (const std::vector<bool>& row : explored) {
		json json_row = json::array();
		for (bool value : row)
			json_row.push_back(value);
		result.push_back(std::move(json_row));
	}
	return result;
}

bool ExploredFromJson(const json& source, const std::string& path,
					  std::vector<std::vector<bool>>& out, std::string& error) {
	if (!source.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t y = 0; y < source.size(); ++y) {
		const std::string row_path = path + "[" + std::to_string(y) + "]";
		if (!source[y].is_array())
			return Fail(error, row_path, "must be an array");
		std::vector<bool> row;
		row.reserve(source[y].size());
		for (std::size_t x = 0; x < source[y].size(); ++x) {
			if (!source[y][x].is_boolean())
				return Fail(error, row_path + "[" + std::to_string(x) + "]",
							"must be a boolean");
			row.push_back(source[y][x].get<bool>());
		}
		out.push_back(std::move(row));
	}
	return true;
}

std::string EntityKindName(EntityKind kind) {
	switch (kind) {
		case EntityKind::kPlayer:
			return "player";
		case EntityKind::kRobot:
			return "robot";
		case EntityKind::kFactory:
			return "factory";
		case EntityKind::kCount:
			return "";
	}
	return "";
}

EntityKind EntityKindFromName(const std::string& name) {
	if (name == "player")
		return EntityKind::kPlayer;
	if (name == "robot")
		return EntityKind::kRobot;
	if (name == "factory")
		return EntityKind::kFactory;
	return EntityKind::kCount;
}

json EntityToJson(const EntitySnapshot& entity) {
	json result;
	result["kind"] = EntityKindName(entity.kind);
	result["position"] = CoordinateParser::ToString(entity.position);
	result["is_enemy"] = entity.is_enemy;
	result["level"] = entity.level;
	result["hp"] = entity.hp;

	if (entity.kind == EntityKind::kPlayer ||
		entity.kind == EntityKind::kRobot) {
		result["energy"] = entity.energy;
		result["exp"] = entity.exp;
		result["move_points"] = entity.move_points;
		result["ability_points"] = entity.ability_points;
		result["abilities"] = AbilitiesToJson(entity.abilities);
		result["statuses"] = StatusesToJson(entity.statuses);
	}

	if (entity.kind == EntityKind::kPlayer) {
		result["map_hidden"] = entity.map_hidden;
		result["explored"] = ExploredToJson(entity.explored);
	} else if (entity.kind == EntityKind::kFactory) {
		result["turns_before_spawn"] = entity.turns_before_spawn;
	}
	return result;
}

bool EntityFromJson(const json& source, const std::string& path,
					EntitySnapshot& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	std::string kind_name;
	if (!ReadString(source, "kind", path, true, kind_name, error))
		return false;
	out.kind = EntityKindFromName(kind_name);
	if (out.kind == EntityKind::kCount)
		return Fail(error, path + ".kind", "unknown entity kind");

	if (!ReadCoordinate(source, "position", path, true, out.position, error))
		return false;
	if (!ReadBool(source, "is_enemy", path, true, out.is_enemy, error))
		return false;
	if (!ReadInt(source, "level", path, true, out.level, error))
		return false;
	if (!ReadInt(source, "hp", path, true, out.hp, error))
		return false;

	if (out.kind == EntityKind::kPlayer || out.kind == EntityKind::kRobot) {
		if (!ReadInt(source, "energy", path, true, out.energy, error))
			return false;
		if (!ReadInt(source, "exp", path, true, out.exp, error))
			return false;
		if (!ReadInt(source, "move_points", path, true, out.move_points, error))
			return false;
		if (!ReadInt(source, "ability_points", path, true, out.ability_points,
					 error))
			return false;

		if (const json* abilities = Field(source, "abilities")) {
			if (!AbilitiesFromJson(*abilities, path + ".abilities",
								   out.abilities, error))
				return false;
		}
		if (const json* statuses = Field(source, "statuses")) {
			if (!StatusesFromJson(*statuses, path + ".statuses", out.statuses,
								  error))
				return false;
		}
	}

	if (out.kind == EntityKind::kPlayer) {
		if (!ReadBool(source, "map_hidden", path, false, out.map_hidden, error))
			return false;
		if (const json* explored = Field(source, "explored")) {
			if (!ExploredFromJson(*explored, path + ".explored", out.explored,
								  error))
				return false;
		}
	} else if (out.kind == EntityKind::kFactory) {
		out.turns_before_spawn = factory_config::kBaseTurnForSpawn;
		if (!ReadInt(source, "turns_before_spawn", path, false,
					 out.turns_before_spawn, error))
			return false;
	}
	return true;
}

json EntitiesToJson(const std::vector<EntitySnapshot>& entities) {
	json result = json::array();
	for (const EntitySnapshot& entity : entities)
		result.push_back(EntityToJson(entity));
	return result;
}

bool EntitiesFromJson(const json& source, const std::string& path,
					  std::vector<EntitySnapshot>& out, std::string& error) {
	if (!source.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t i = 0; i < source.size(); ++i) {
		EntitySnapshot entity;
		if (!EntityFromJson(source[i], path + "[" + std::to_string(i) + "]",
							entity, error))
			return false;
		out.push_back(std::move(entity));
	}
	return true;
}

json WorldToJson(const WorldSnapshot& world) {
	json result;
	result["stage_name"] = world.stage_name;
	result["width"] = world.width;
	result["height"] = world.height;
	result["cells"] = CellsToJson(world.cells);
	result["entities"] = EntitiesToJson(world.entities);
	result["turn_counter"] = world.turn_counter;
	result["frozen"] = world.frozen;
	result["game_over"] = world.game_over;
	return result;
}

bool WorldFromJson(const json& source, const std::string& path,
				   WorldSnapshot& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	if (!ReadString(source, "stage_name", path, false, out.stage_name, error))
		return false;
	if (!ReadInt(source, "width", path, true, out.width, error))
		return false;
	if (!ReadInt(source, "height", path, true, out.height, error))
		return false;

	const json* cells = nullptr;
	if (!ReadArray(source, "cells", path, true, cells, error))
		return false;
	if (!CellsFromJson(*cells, path + ".cells", out.cells, error))
		return false;

	const json* entities = nullptr;
	if (!ReadArray(source, "entities", path, true, entities, error))
		return false;
	if (!EntitiesFromJson(*entities, path + ".entities", out.entities, error))
		return false;

	if (!ReadInt(source, "turn_counter", path, true, out.turn_counter, error))
		return false;
	if (!ReadBool(source, "frozen", path, true, out.frozen, error))
		return false;
	return ReadBool(source, "game_over", path, true, out.game_over, error);
}

json LevelToJson(const LevelConfig& level) {
	return json::parse(LevelJson::Serialize(level));
}

bool LevelFromJson(const json& source, const std::string& path,
				   LevelConfig& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	const json* stages = Field(source, "stages");
	if (stages != nullptr && !stages->is_array())
		return Fail(error, path + ".stages", "must be an array");

	if (stages == nullptr || stages->empty()) {
		return ReadString(source, "name", path, true, out.name, error);
	}

	std::string level_error;
	if (!LevelJson::Deserialize(source.dump(), out, level_error))
		return Fail(error, path, level_error);
	return true;
}

json GameToJson(const GameSnapshot& game) {
	json result;
	result["mode"] = GameModeName::ToName(game.mode);
	result["game_seed"] = game.game_seed;
	result["stage_index"] = game.stage_index;
	result["stage_count"] = game.stage_count;
	result["random_state"] = game.random_state;
	result["level"] = LevelToJson(game.level);
	result["world"] = WorldToJson(game.world);
	return result;
}

bool GameFromJson(const json& source, const std::string& path,
				  GameSnapshot& out, std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	std::string mode_name;
	if (!ReadString(source, "mode", path, true, mode_name, error))
		return false;
	out.mode = GameModeName::FromName(mode_name);
	if (out.mode == GameMode::kCount)
		return Fail(error, path + ".mode", "unknown game mode");

	if (!ReadUInt32(source, "game_seed", path, true, out.game_seed, error))
		return false;

	if (!ReadInt(source, "stage_index", path, true, out.stage_index, error))
		return false;
	if (!ReadInt(source, "stage_count", path, true, out.stage_count, error))
		return false;
	if (!ReadString(source, "random_state", path, true, out.random_state,
					error))
		return false;

	const json* level = nullptr;
	if (!ReadObject(source, "level", path, true, level, error))
		return false;
	if (!LevelFromJson(*level, path + ".level", out.level, error))
		return false;

	const json* world = nullptr;
	if (!ReadObject(source, "world", path, true, world, error))
		return false;
	return WorldFromJson(*world, path + ".world", out.world, error);
}
}  // namespace

SaveData SaveSerializer::Capture(const IGame& game, const std::string& name,
								 const std::string& saved_at) {
	SaveData data;
	data.name = name;
	data.saved_at = saved_at;
	data.game.mode = game.mode();
	data.game.game_seed = game.game_seed();
	data.game.stage_index = game.stage_index();
	data.game.stage_count = game.stage_count();
	data.game.random_state = game.random_state();
	data.game.level = game.level();
	data.game.world = game.world().Snapshot();
	return data;
}

std::string SaveSerializer::Serialize(const SaveData& data) {
	json result;
	result["version"] = data.version;
	result["name"] = data.name;
	result["saved_at"] = data.saved_at;
	result["game"] = GameToJson(data.game);
	return result.dump(2);
}

bool SaveSerializer::Deserialize(const std::string& text, SaveData& data,
								 std::string& error) {
	try {
		json source = json::parse(text);
		if (!source.is_object())
			return Fail(error, "", "save must be an object");

		SaveData parsed;
		if (!ReadInt(source, "version", "", true, parsed.version, error))
			return false;
		if (!ReadString(source, "name", "", true, parsed.name, error))
			return false;
		if (!ReadString(source, "saved_at", "", true, parsed.saved_at, error))
			return false;

		const json* game = nullptr;
		if (!ReadObject(source, "game", "", true, game, error))
			return false;
		if (!GameFromJson(*game, "game", parsed.game, error))
			return false;

		data = std::move(parsed);
		return true;
	} catch (const json::exception& exception) {
		error = std::string("invalid json: ") + exception.what();
		return false;
	}
}
