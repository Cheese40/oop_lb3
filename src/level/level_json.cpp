#include "level_json.h"

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include <nlohmann/json.hpp>

#include "json/json_io.h"
#include "level/stage_config.h"
#include "level/stage_validator.h"
#include "parser/coordinate_parser.h"
#include "statuses/status_type_name.h"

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

bool ParseSpawnType(const std::string& name, SpawnType& out) {
	if (name == "enemy") {
		out = SpawnType::kEnemy;
		return true;
	}
	if (name == "ally") {
		out = SpawnType::kAlly;
		return true;
	}
	if (name == "enemy_factory") {
		out = SpawnType::kEnemyFactory;
		return true;
	}
	if (name == "ally_factory") {
		out = SpawnType::kAllyFactory;
		return true;
	}
	return false;
}

std::string SpawnTypeName(SpawnType type) {
	switch (type) {
		case SpawnType::kEnemy:
			return "enemy";
		case SpawnType::kAlly:
			return "ally";
		case SpawnType::kEnemyFactory:
			return "enemy_factory";
		case SpawnType::kAllyFactory:
			return "ally_factory";
	}
	return "";
}

bool ReadStatuses(const json& value, const std::string& path,
				  std::vector<StatusType>& out, std::string& error) {
	if (!value.is_array())
		return Fail(error, path, "must be an array");
	out.clear();
	for (std::size_t i = 0; i < value.size(); ++i) {
		if (!value[i].is_string())
			return Fail(error, path + "[" + std::to_string(i) + "]",
						"must be a string");
		StatusType type = StatusTypeName::FromName(value[i].get<std::string>());
		if (type == StatusType::kCount)
			return Fail(error, path + "[" + std::to_string(i) + "]",
						"unknown status type");
		out.push_back(type);
	}
	return true;
}

bool ParseCells(const json& array, const std::string& path,
				std::vector<CellConfig>& out, std::string& error) {
	for (std::size_t i = 0; i < array.size(); ++i) {
		std::string cell_path = path + "[" + std::to_string(i) + "]";
		if (!array[i].is_object())
			return Fail(error, cell_path, "must be an object");

		CellConfig cell;
		if (!ReadCoordinate(array[i], "position", cell_path, true,
							cell.position, error))
			return false;

		const json* passable = Field(array[i], "passable");
		if (passable != nullptr) {
			if (!passable->is_boolean())
				return Fail(error, cell_path + ".passable",
							"must be a boolean");
			cell.passable = passable->get<bool>();
		}

		int move_cost = 0;
		if (!ReadInt(array[i], "move_cost", cell_path, false, move_cost, error))
			return false;
		if (Field(array[i], "move_cost") != nullptr) {
			if (move_cost < 0)
				return Fail(error, cell_path + ".move_cost",
							"must not be negative");
			cell.move_cost = move_cost;
		}

		if (const json* statuses = Field(array[i], "statuses")) {
			if (!ReadStatuses(*statuses, cell_path + ".statuses", cell.statuses,
							  error))
				return false;
		}

		out.push_back(std::move(cell));
	}
	return true;
}

bool ParseMap(const json& rows, const std::string& path, int width, int height,
			  bool default_passable, ExplicitTerrain& terrain,
			  std::string& error) {
	if (!rows.is_array())
		return Fail(error, path, "must be an array");
	if (static_cast<int>(rows.size()) != height)
		return Fail(error, path,
					"must contain exactly " + std::to_string(height) + " rows");

	for (int y = 0; y < height; ++y) {
		if (!rows[static_cast<std::size_t>(y)].is_string())
			return Fail(error, path + "[" + std::to_string(y) + "]",
						"must be a string");
		std::string row = rows[static_cast<std::size_t>(y)].get<std::string>();
		if (static_cast<int>(row.size()) != width)
			return Fail(error, path + "[" + std::to_string(y) + "]",
						"must be exactly " + std::to_string(width) +
							" characters wide");

		for (int x = 0; x < width; ++x) {
			char symbol = row[static_cast<std::size_t>(x)];
			if (symbol != '#' && symbol != '.')
				return Fail(error, path + "[" + std::to_string(y) + "]",
							"supports only '#' and '.'");
			bool passable = symbol == '.';
			if (passable == default_passable)
				continue;
			CellConfig cell;
			cell.position = {x, y};
			cell.passable = passable;
			terrain.cells.push_back(cell);
		}
	}
	return true;
}

bool ParseGridConfig(const json& source, const std::string& path,
					 GridConfig& grid, std::string& error) {
	if (!ReadInt(source, "impassable_chance", path, false,
				 grid.impassable_chance, error))
		return false;
	if (!ReadInt(source, "min_move_cost", path, false, grid.min_move_cost,
				 error))
		return false;
	if (!ReadInt(source, "max_move_cost", path, false, grid.max_move_cost,
				 error))
		return false;
	if (!ReadInt(source, "status_percent", path, false, grid.status_percent,
				 error))
		return false;

	if (grid.impassable_chance < 0 || grid.impassable_chance > 100)
		return Fail(error, path + ".impassable_chance",
					"must be between 0 and 100");
	if (grid.status_percent < 0 || grid.status_percent > 100)
		return Fail(error, path + ".status_percent",
					"must be between 0 and 100");
	if (grid.min_move_cost < 0)
		return Fail(error, path + ".min_move_cost", "must not be negative");
	if (grid.max_move_cost < grid.min_move_cost)
		return Fail(error, path + ".max_move_cost",
					"must not be less than min_move_cost");
	return true;
}

bool ParseTerrain(const json& source, const std::string& path, Terrain& terrain,
				  std::string& error) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	const json* seed = Field(source, "seed");

	if (seed != nullptr) {
		GeneratedTerrain generated;
		if (!ReadUInt32(source, "seed", path, true, generated.seed, error))
			return false;

		if (!ParseGridConfig(source, path, generated.grid, error))
			return false;

		if (const json* cells = Field(source, "cells")) {
			if (!cells->is_array())
				return Fail(error, path + ".cells", "must be an array");
			if (!ParseCells(*cells, path + ".cells", generated.cells, error))
				return false;
		}

		terrain = generated;
		return true;
	}

	ExplicitTerrain explicit_terrain;
	if (!ReadBool(source, "default_passable", path, false,
				  explicit_terrain.default_passable, error))
		return false;
	if (!ReadInt(source, "default_move_cost", path, false,
				 explicit_terrain.default_move_cost, error))
		return false;
	if (explicit_terrain.default_move_cost < 0)
		return Fail(error, path + ".default_move_cost", "must not be negative");

	if (const json* cells = Field(source, "cells")) {
		if (!cells->is_array())
			return Fail(error, path + ".cells", "must be an array");
		if (!ParseCells(*cells, path + ".cells", explicit_terrain.cells, error))
			return false;
	}

	terrain = explicit_terrain;
	return true;
}

bool ParseSpawns(const json& array, const std::string& path,
				 std::vector<StageSpawn>& out, std::string& error) {
	for (std::size_t i = 0; i < array.size(); ++i) {
		std::string spawn_path = path + "[" + std::to_string(i) + "]";
		if (!array[i].is_object())
			return Fail(error, spawn_path, "must be an object");

		StageSpawn spawn;

		std::string type;
		if (!ReadString(array[i], "type", spawn_path, true, type, error))
			return false;
		if (!ParseSpawnType(type, spawn.type))
			return Fail(error, spawn_path + ".type", "unknown spawn type");

		if (!ReadCoordinate(array[i], "position", spawn_path, true,
							spawn.position, error))
			return false;
		if (!ReadInt(array[i], "level", spawn_path, false, spawn.level, error))
			return false;

		out.push_back(spawn);
	}
	return true;
}

json StatusesToJson(const std::vector<StatusType>& statuses) {
	json result = json::array();
	for (StatusType type : statuses)
		result.push_back(StatusTypeName::ToName(type));
	return result;
}

json CellsToJson(const std::vector<CellConfig>& cells) {
	json result = json::array();
	for (const CellConfig& cell : cells) {
		json entry;
		entry["position"] = CoordinateParser::ToString(cell.position);
		if (cell.passable.has_value())
			entry["passable"] = *cell.passable;
		if (cell.move_cost.has_value())
			entry["move_cost"] = *cell.move_cost;
		if (!cell.statuses.empty())
			entry["statuses"] = StatusesToJson(cell.statuses);
		result.push_back(std::move(entry));
	}
	return result;
}

json StageToJson(const StageConfig& stage) {
	json result;
	result["name"] = stage.name;
	result["width"] = stage.width;
	result["height"] = stage.height;
	result["player_position"] =
		CoordinateParser::ToString(stage.player_position);

	if (const auto* generated = std::get_if<GeneratedTerrain>(&stage.terrain)) {
		json terrain;
		terrain["seed"] = generated->seed;
		terrain["impassable_chance"] = generated->grid.impassable_chance;
		terrain["min_move_cost"] = generated->grid.min_move_cost;
		terrain["max_move_cost"] = generated->grid.max_move_cost;
		terrain["status_percent"] = generated->grid.status_percent;
		if (!generated->cells.empty())
			terrain["cells"] = CellsToJson(generated->cells);
		result["terrain"] = std::move(terrain);
	} else {
		const ExplicitTerrain& explicit_terrain =
			std::get<ExplicitTerrain>(stage.terrain);
		json terrain;
		terrain["default_passable"] = explicit_terrain.default_passable;
		terrain["default_move_cost"] = explicit_terrain.default_move_cost;
		if (!explicit_terrain.cells.empty())
			terrain["cells"] = CellsToJson(explicit_terrain.cells);
		result["terrain"] = std::move(terrain);
	}

	json spawns = json::array();
	for (const StageSpawn& spawn : stage.spawns) {
		json entry;
		entry["type"] = SpawnTypeName(spawn.type);
		entry["position"] = CoordinateParser::ToString(spawn.position);
		entry["level"] = spawn.level;
		spawns.push_back(std::move(entry));
	}
	result["spawns"] = std::move(spawns);
	return result;
}

bool StageFromJson(const json& source, StageConfig& stage, std::string& error,
				   const std::string& path) {
	if (!source.is_object())
		return Fail(error, path, "must be an object");

	StageConfig parsed;
	if (!ReadString(source, "name", path, false, parsed.name, error))
		return false;
	if (!ReadInt(source, "width", path, true, parsed.width, error))
		return false;
	if (!ReadInt(source, "height", path, true, parsed.height, error))
		return false;
	if (!ReadCoordinate(source, "player_position", path, true,
						parsed.player_position, error))
		return false;

	const json* terrain = nullptr;
	if (!ReadObject(source, "terrain", path, true, terrain, error))
		return false;

	if (Field(*terrain, "seed") != nullptr && Field(*terrain, "map") != nullptr)
		return Fail(error, path + ".terrain",
					"\"seed\" and \"map\" cannot be used together");

	Terrain parsed_terrain;
	if (!ParseTerrain(*terrain, path + ".terrain", parsed_terrain, error))
		return false;

	if (const auto* explicit_terrain =
			std::get_if<ExplicitTerrain>(&parsed_terrain)) {
		if (const json* map = Field(*terrain, "map")) {
			ExplicitTerrain with_map = *explicit_terrain;
			with_map.cells.clear();
			if (!ParseMap(*map, path + ".terrain.map", parsed.width,
						  parsed.height, with_map.default_passable, with_map,
						  error))
				return false;
			with_map.cells.insert(with_map.cells.end(),
								  explicit_terrain->cells.begin(),
								  explicit_terrain->cells.end());
			parsed_terrain = with_map;
		}
	}
	parsed.terrain = parsed_terrain;

	if (const json* spawns = Field(source, "spawns")) {
		if (!spawns->is_array())
			return Fail(error, path + ".spawns", "must be an array");
		if (!ParseSpawns(*spawns, path + ".spawns", parsed.spawns, error))
			return false;
	}

	std::string validation_error;
	if (!StageValidator::Validate(parsed, validation_error))
		return Fail(error, path, validation_error);

	stage = std::move(parsed);
	return true;
}
}  // namespace

std::string LevelJson::Serialize(const LevelConfig& level) {
	json result;
	result["name"] = level.name;

	json stages = json::array();
	for (const StageConfig& stage : level.stages)
		stages.push_back(StageToJson(stage));
	result["stages"] = std::move(stages);
	return result.dump(2);
}

bool LevelJson::Deserialize(const std::string& text, LevelConfig& level,
							std::string& error) {
	try {
		json source = json::parse(text);
		if (!source.is_object())
			return Fail(error, "", "level must be an object");

		LevelConfig parsed;
		if (!ReadString(source, "name", "", true, parsed.name, error))
			return false;

		const json* stages = nullptr;
		if (!ReadArray(source, "stages", "", true, stages, error))
			return false;
		if (stages->empty())
			return Fail(error, "stages", "must not be empty");

		for (std::size_t i = 0; i < stages->size(); ++i) {
			std::string path = "stages[" + std::to_string(i) + "]";
			StageConfig stage;
			if (!StageFromJson((*stages)[i], stage, error, path))
				return false;
			if (stage.name.empty())
				stage.name = "Stage " + std::to_string(i + 1);
			parsed.stages.push_back(std::move(stage));
		}

		level = std::move(parsed);
		return true;
	} catch (const json::exception& exception) {
		error = std::string("invalid json: ") + exception.what();
		return false;
	}
}

std::string LevelJson::SerializeStage(const StageConfig& stage) {
	return StageToJson(stage).dump(2);
}

bool LevelJson::DeserializeStage(const std::string& text, StageConfig& stage,
								 std::string& error) {
	try {
		json source = json::parse(text);
		return StageFromJson(source, stage, error, "stage");
	} catch (const json::exception& exception) {
		error = std::string("invalid json: ") + exception.what();
		return false;
	}
}
