#ifndef WORLD_WORLD_H_
#define WORLD_WORLD_H_

#include <memory>
#include <string>
#include <vector>

#include "game_grid/game_grid.h"
#include "level/stage_config.h"
#include "types/random.h"
#include "types/types.h"
#include "world/world_snapshot.h"

class Entity;
class Robot;
class Player;
class Factory;

struct StageLoadResult {
	bool success = true;
	std::string error;
};

class World {
private:
	Random& random_;
	std::vector<std::unique_ptr<Entity>> entities_;
	GameGrid grid_;
	Player* player_;
	bool game_over_ = false;
	int turn_counter_ = 0;
	bool frozen_ = false;

	StageConfig stage_;

	void ApplyCellStatuses(Robot& robot, Cell& cell);
	void RemoveAllExceptPlayer();
	void MakeAreaPassable(Coordinate pos, int size);
	bool SpawnFromConfig(const StageSpawn& spawn);

public:
	explicit World(Random& random);
	~World();

	StageLoadResult LoadStage(const StageConfig& stage);
	WorldSnapshot Snapshot() const;
	bool Restore(const WorldSnapshot& snapshot, std::string& error);

	void UpdateCellStatuses();

	void ProcessActionResult(const ActionResult& result);

	bool MoveRobot(Robot* robot, int dx, int dy);
	bool UseAbility(Robot& robot, AbilityType type, Coordinate target,
					ScreenCallback refresh_ui);

	bool AddEntity(std::unique_ptr<Entity> entity);
	void RemoveDeadEntities();

	void PlaceOnGrid(Entity* entity);
	void RemoveFromGrid(Entity* entity);

	bool SpawnRobot(Coordinate pos, int level, bool is_enemy);
	bool SpawnFactory(Coordinate pos, int level, bool is_enemy);
	bool Kill(Coordinate pos);
	bool Kill(Entity* entity);

	void IncreaseTurnCounter() { turn_counter_++; }
	void FreezeNpc() { frozen_ = !frozen_; }
	void EndGame() { game_over_ = true; }

	void set_passability(Coordinate pos, bool state);

	bool is_frozen() const { return frozen_; }
	bool is_player_dead() const;
	bool has_alive_enemies() const;
	bool is_game_over_requested() const { return game_over_; }
	Random& random() { return random_; }
	const GameGrid& grid() const { return grid_; }
	const StageConfig& stage() const { return stage_; }
	std::vector<Entity*> entities() const;
	Player* player() const { return player_; }
	int turn_counter() const { return turn_counter_; }
};

#endif
