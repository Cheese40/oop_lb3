#include "world.h"

#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include "abilities/abilities_config.h"
#include "abilities/ability_factory.h"
#include "abilities/upgradable_ability.h"
#include "entities/entity.h"
#include "entities/factory.h"
#include "entities/player.h"
#include "entities/robot.h"
#include "level/generators/terrain_generator.h"
#include "level/stage_validator.h"
#include "statuses/status_factory.h"

namespace {
AbilitySnapshot CaptureAbility(const Ability& ability) {
	AbilitySnapshot snapshot;
	snapshot.type = ability.type();
	if (const auto* upgradable =
			dynamic_cast<const UpgradableAbility*>(&ability))
		snapshot.level = upgradable->level();
	return snapshot;
}

void CaptureRobot(const Robot& robot, EntitySnapshot& snapshot) {
	snapshot.level = robot.level();
	snapshot.hp = robot.hp();
	snapshot.energy = robot.energy();
	snapshot.exp = robot.exp();
	snapshot.move_points = robot.move_points();
	snapshot.ability_points = robot.abilities().points();
	snapshot.abilities.clear();
	for (const auto& ability : robot.abilities().all())
		snapshot.abilities.push_back(CaptureAbility(*ability));
	snapshot.statuses.clear();
	for (const auto& status : robot.statuses().all())
		snapshot.statuses.push_back(status->ToSnapshot());
}

bool RestoreRobot(Robot& robot, const EntitySnapshot& snapshot,
				  std::string& error) {
	if (!robot.SetStat(StatType::kLevel, snapshot.level)) {
		error = "invalid robot level";
		return false;
	}

	robot.statuses().Clear();
	robot.abilities().Clear();
	robot.abilities().change_points(snapshot.ability_points -
									robot.abilities().points());

	for (const AbilitySnapshot& ability_snapshot : snapshot.abilities) {
		auto ability = AbilityFactory::Create(ability_snapshot.type,
											  ability_snapshot.level);
		if (!ability || !robot.abilities().Add(std::move(ability))) {
			error = "cannot restore ability";
			return false;
		}
	}

	robot.RestoreStats(snapshot.hp, snapshot.energy, snapshot.exp,
					   snapshot.move_points);
	for (const StatusSnapshot& status_snapshot : snapshot.statuses) {
		auto status =
			StatusFactory::FromSnapshot(status_snapshot, robot.max_hp());
		if (!status) {
			error = "cannot restore status";
			return false;
		}
		robot.statuses().Add(std::move(status));
	}
	return true;
}
}  // namespace

World::World(Random& random)
	: random_(random), grid_(random), player_(nullptr) {
	grid_.Reset(1, 1, true, stage_defaults::kMoveCost, {});

	auto player = std::make_unique<Player>(0, Coordinate{0, 0}, 1, 1);
	player_ = player.get();
	entities_.push_back(std::move(player));
	PlaceOnGrid(player_);
}

World::~World() = default;

StageLoadResult World::LoadStage(const StageConfig& stage) {
	std::string error;
	if (!StageValidator::Validate(stage, error))
		return {false, error};

	bool is_generated = std::holds_alternative<GeneratedTerrain>(stage.terrain);

	std::vector<CellConfig> cells;
	bool default_passable = true;
	int default_move_cost = stage_defaults::kMoveCost;

	if (const auto* generated = std::get_if<GeneratedTerrain>(&stage.terrain)) {
		cells = TerrainGenerator::Generate(generated->seed, stage.width,
										   stage.height, generated->grid);
		TerrainGenerator::ApplyOverrides(cells, generated->cells);
	} else if (const auto* explicit_terrain =
				   std::get_if<ExplicitTerrain>(&stage.terrain)) {
		cells = explicit_terrain->cells;
		default_passable = explicit_terrain->default_passable;
		default_move_cost = explicit_terrain->default_move_cost;
	}

	grid_.Reset(stage.width, stage.height, default_passable, default_move_cost,
				cells);
	RemoveAllExceptPlayer();

	if (player_ != nullptr) {
		Coordinate start = stage.player_position;
		if (is_generated)
			set_passability(start, true);
		player_->ResetExploration(start, grid_.width(), grid_.height());
		player_->PrepareForLevel();
		PlaceOnGrid(player_);
	}

	for (const StageSpawn& spawn : stage.spawns) {
		if (is_generated)
			MakeAreaPassable(spawn.position, spawn.size());
		SpawnFromConfig(spawn);
	}

	stage_ = stage;
	turn_counter_ = 0;
	game_over_ = false;
	frozen_ = false;
	return {true, ""};
}

WorldSnapshot World::Snapshot() const {
	WorldSnapshot snapshot;
	snapshot.stage_name = stage_.name;
	snapshot.width = grid_.width();
	snapshot.height = grid_.height();
	snapshot.cells.reserve(static_cast<std::size_t>(snapshot.width) *
						   snapshot.height);
	for (int y = 0; y < snapshot.height; ++y) {
		for (int x = 0; x < snapshot.width; ++x) {
			const Cell& cell = grid_.cell({x, y});
			CellSnapshot cell_snapshot;
			cell_snapshot.position = {x, y};
			cell_snapshot.passable = !cell.is_impassable();
			cell_snapshot.move_cost = cell.move_cost();
			cell_snapshot.statuses = cell.statuses();
			snapshot.cells.push_back(std::move(cell_snapshot));
		}
	}

	snapshot.turn_counter = turn_counter_;
	snapshot.frozen = frozen_;
	snapshot.game_over = game_over_;
	snapshot.entities.reserve(entities_.size());

	for (const auto& entity : entities_) {
		EntitySnapshot entity_snapshot;
		entity_snapshot.position = entity->position();
		entity_snapshot.is_enemy = entity->is_enemy();
		entity_snapshot.hp = entity->hp();

		if (const auto* player = dynamic_cast<const Player*>(entity.get())) {
			entity_snapshot.kind = EntityKind::kPlayer;
			CaptureRobot(*player, entity_snapshot);
			entity_snapshot.is_enemy = false;
			entity_snapshot.map_hidden = player->is_map_hidden();
			entity_snapshot.explored.assign(
				snapshot.height, std::vector<bool>(snapshot.width, false));
			for (int y = 0; y < snapshot.height; ++y)
				for (int x = 0; x < snapshot.width; ++x)
					entity_snapshot.explored[y][x] =
						player->has_explored({x, y});
		} else if (const auto* factory =
					   dynamic_cast<const Factory*>(entity.get())) {
			entity_snapshot.kind = EntityKind::kFactory;
			entity_snapshot.level = factory->level();
			entity_snapshot.turns_before_spawn = factory->turns_before_spawn();
		} else if (const auto* robot =
					   dynamic_cast<const Robot*>(entity.get())) {
			entity_snapshot.kind = EntityKind::kRobot;
			CaptureRobot(*robot, entity_snapshot);
		} else {
			continue;
		}

		snapshot.entities.push_back(std::move(entity_snapshot));
	}
	return snapshot;
}

bool World::Restore(const WorldSnapshot& snapshot, std::string& error) {
	if (snapshot.width < 1 || snapshot.height < 1) {
		error = "invalid field size";
		return false;
	}

	std::vector<CellConfig> cells;
	cells.reserve(snapshot.cells.size());
	for (const CellSnapshot& cell_snapshot : snapshot.cells) {
		CellConfig cell;
		cell.position = cell_snapshot.position;
		cell.passable = cell_snapshot.passable;
		cell.move_cost = cell_snapshot.move_cost;
		cell.statuses = cell_snapshot.statuses;
		cells.push_back(std::move(cell));
	}

	grid_.Reset(snapshot.width, snapshot.height, true, 0, cells);
	RemoveAllExceptPlayer();
	if (player_ == nullptr) {
		error = "player is missing";
		return false;
	}

	const EntitySnapshot* player_snapshot = nullptr;
	for (const EntitySnapshot& entity_snapshot : snapshot.entities) {
		if (entity_snapshot.kind != EntityKind::kPlayer)
			continue;
		if (player_snapshot != nullptr) {
			error = "duplicate player";
			return false;
		}
		player_snapshot = &entity_snapshot;
	}
	if (player_snapshot == nullptr) {
		error = "player is missing";
		return false;
	}

	if (!grid_.is_area_available(player_snapshot->position, 1, 1)) {
		error = "cannot place player";
		return false;
	}

	player_->ResetExploration(player_snapshot->position, snapshot.width,
							  snapshot.height);
	if (!RestoreRobot(*player_, *player_snapshot, error))
		return false;
	if (!player_->RestoreExploration(player_snapshot->explored,
									 player_snapshot->map_hidden)) {
		error = "invalid explored map";
		return false;
	}
	PlaceOnGrid(player_);

	for (const EntitySnapshot& entity_snapshot : snapshot.entities) {
		if (entity_snapshot.kind == EntityKind::kPlayer)
			continue;

		if (entity_snapshot.kind == EntityKind::kRobot) {
			auto robot = std::make_unique<Robot>(
				entity_snapshot.level, entity_snapshot.position,
				entity_snapshot.is_enemy, ability_sets::kNpcAbilities);
			if (!RestoreRobot(*robot, entity_snapshot, error))
				return false;
			if (!AddEntity(std::move(robot))) {
				error = "cannot place robot";
				return false;
			}
		} else if (entity_snapshot.kind == EntityKind::kFactory) {
			auto factory = std::make_unique<Factory>(
				entity_snapshot.level, entity_snapshot.position,
				entity_snapshot.is_enemy, entity_snapshot.turns_before_spawn);
			int damage = factory->max_hp() - entity_snapshot.hp;
			if (damage > 0)
				factory->TakeDamage(damage);
			if (!AddEntity(std::move(factory))) {
				error = "cannot place factory";
				return false;
			}
		} else {
			error = "unknown entity kind";
			return false;
		}
	}

	StageConfig stage;
	stage.name = snapshot.stage_name;
	stage.width = snapshot.width;
	stage.height = snapshot.height;
	stage.player_position = player_snapshot->position;
	ExplicitTerrain terrain;
	terrain.default_passable = true;
	terrain.default_move_cost = 0;
	terrain.cells = std::move(cells);
	stage.terrain = std::move(terrain);
	stage.spawns.clear();
	stage_ = std::move(stage);

	turn_counter_ = snapshot.turn_counter;
	frozen_ = snapshot.frozen;
	game_over_ = snapshot.game_over;
	return true;
}

void World::RemoveAllExceptPlayer() {
	for (auto it = entities_.begin(); it != entities_.end();) {
		if (it->get() == player_) {
			++it;
			continue;
		}
		it = entities_.erase(it);
	}
}

void World::MakeAreaPassable(Coordinate pos, int size) {
	for (int dy = 0; dy < size; ++dy)
		for (int dx = 0; dx < size; ++dx)
			set_passability(pos.Shifted(dx, dy), true);
}

bool World::SpawnFromConfig(const StageSpawn& spawn) {
	switch (spawn.type) {
		case SpawnType::kEnemy:
			return SpawnRobot(spawn.position, spawn.level, true);
		case SpawnType::kAlly:
			return SpawnRobot(spawn.position, spawn.level, false);
		case SpawnType::kEnemyFactory:
			return SpawnFactory(spawn.position, spawn.level, true);
		case SpawnType::kAllyFactory:
			return SpawnFactory(spawn.position, spawn.level, false);
	}
	return false;
}

void World::UpdateCellStatuses() {
	grid_.UpdateCellStatuses(player_->position());
}

void World::ProcessActionResult(const ActionResult& result) {
	for (Entity* entity : result.killed_entities)
		RemoveFromGrid(entity);
}

void World::RemoveFromGrid(Entity* entity) {
	grid_.Remove(entity);
}

void World::ApplyCellStatuses(Robot& robot, Cell& cell) {
	StatusType type = cell.RemoveRandomStatus(random_);
	if (type == StatusType::kCount)
		return;

	auto status = StatusFactory::Create(type, robot.level(), robot.max_hp());
	if (status)
		robot.statuses().Add(std::move(status));
}

bool World::MoveRobot(Robot* robot, int dx, int dy) {
	Coordinate before = robot->position();
	RemoveFromGrid(robot);
	const Cell& target = grid_.cell(robot->position().Shifted(dx, dy));
	ActionResult result = robot->Move(dx, dy, target);
	PlaceOnGrid(robot);
	ProcessActionResult(result);

	if (result.success && robot->position() != before)
		ApplyCellStatuses(*robot, grid_.cell_mutable(robot->position()));

	return result.success;
}

bool World::UseAbility(Robot& robot, AbilityType type, Coordinate target,
					   ScreenCallback refresh_ui) {
	if (!robot.can_use_ability(type))
		return false;

	Coordinate before = robot.position();
	ActionResult result = robot.UseAbility(type, target, grid_, refresh_ui);
	ProcessActionResult(result);
	if (result.success && robot.position() != before)
		ApplyCellStatuses(robot, grid_.cell_mutable(robot.position()));
	refresh_ui(0);
	return result.success;
}

void World::PlaceOnGrid(Entity* entity) {
	grid_.Place(entity);
}

void World::RemoveDeadEntities() {
	for (auto it = entities_.begin(); it != entities_.end();) {
		Entity* entity = it->get();
		if (!entity->is_alive() && entity != player_) {
			RemoveFromGrid(entity);
			it = entities_.erase(it);
		} else {
			++it;
		}
	}
}

bool World::AddEntity(std::unique_ptr<Entity> entity) {
	if (!entity)
		return false;
	if (!grid_.is_area_available(entity->position(), entity->size(),
								 entity->size()))
		return false;

	PlaceOnGrid(entity.get());
	entities_.push_back(std::move(entity));
	return true;
}

bool World::SpawnRobot(Coordinate pos, int level, bool is_enemy) {
	if (!(0 <= level && level <= Robot::kMaxLevel))
		return false;
	return AddEntity(std::make_unique<Robot>(level, pos, is_enemy,
											 ability_sets::kNpcAbilities));
}

bool World::SpawnFactory(Coordinate pos, int level, bool is_enemy) {
	if (!(0 <= level && level <= Factory::kMaxLevel))
		return false;
	return AddEntity(std::make_unique<Factory>(level, pos, is_enemy));
}

bool World::Kill(Coordinate pos) {
	return Kill(grid_.entity(pos));
}

bool World::Kill(Entity* entity) {
	if (entity == nullptr)
		return false;
	entity->InstantKill();
	RemoveFromGrid(entity);
	return true;
}

bool World::is_player_dead() const {
	return player_ == nullptr || !player_->is_alive();
}

bool World::has_alive_enemies() const {
	for (const auto& entity : entities_) {
		if (entity->is_alive() && entity->is_enemy())
			return true;
	}
	return false;
}

std::vector<Entity*> World::entities() const {
	std::vector<Entity*> result;
	result.reserve(entities_.size());
	for (const auto& entity : entities_)
		result.push_back(entity.get());
	return result;
}

void World::set_passability(Coordinate pos, bool state) {
	grid_.set_passability(pos, state);
}
