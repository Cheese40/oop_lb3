#include "procedural_stage_builder.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "level/generators/procedural_stage_config.h"
#include "level/generators/terrain_generator.h"
#include "level/stage_scaler.h"
#include "level/seed.h"
#include "types/random.h"

namespace {
class SpawnPlacer {
private:
	int width_;
	int height_;
	std::vector<bool> free_;

	std::size_t Index(Coordinate pos) const {
		return static_cast<std::size_t>(pos.y) *
				   static_cast<std::size_t>(width_) +
			   static_cast<std::size_t>(pos.x);
	}

	bool IsInside(Coordinate pos, int size) const {
		return pos.x >= 0 && pos.y >= 0 && pos.x + size <= width_ &&
			   pos.y + size <= height_;
	}

	bool CanPlace(Coordinate pos, int size) const {
		if (!IsInside(pos, size))
			return false;
		for (int dy = 0; dy < size; ++dy)
			for (int dx = 0; dx < size; ++dx)
				if (!free_[Index(pos.Shifted(dx, dy))])
					return false;
		return true;
	}

	void Block(Coordinate pos, int size) {
		for (int dy = 0; dy < size; ++dy)
			for (int dx = 0; dx < size; ++dx)
				free_[Index(pos.Shifted(dx, dy))] = false;
	}

public:
	SpawnPlacer(int width, int height, const std::vector<CellConfig>& cells)
		: width_(width),
		  height_(height),
		  free_(static_cast<std::size_t>(width) *
					static_cast<std::size_t>(height),
				false) {
		for (const CellConfig& cell : cells) {
			if (!cell.passable.value_or(false))
				continue;
			if (!IsInside(cell.position, 1))
				continue;
			free_[Index(cell.position)] = true;
		}
	}

	void KeepClear(Coordinate center, int radius) {
		for (int y = 0; y < height_; ++y)
			for (int x = 0; x < width_; ++x)
				if (Coordinate{x, y}.DistanceTo(center) < radius)
					free_[Index({x, y})] = false;
	}

	bool Place(std::vector<StageSpawn>& spawns, SpawnType type, int level,
			   Random& random) {
		int size = SpawnSize(type);

		std::vector<Coordinate> candidates;
		for (int y = 0; y + size <= height_; ++y)
			for (int x = 0; x + size <= width_; ++x)
				if (CanPlace({x, y}, size))
					candidates.push_back({x, y});

		if (candidates.empty())
			return false;

		Coordinate pos = candidates[random.Index(candidates.size())];
		Block(pos, size);
		spawns.push_back({type, pos, level});
		return true;
	}
};
}  // namespace

StageConfig ProceduralStageBuilder::Build(std::uint32_t game_seed,
										  int stage_index) {
	StageConfig stage;
	stage.name = "Stage " + std::to_string(stage_index + 1);
	stage.width = stage_defaults::kWidth;
	stage.height = stage_defaults::kHeight;
	stage.player_position = {procedural_stage_config::kPlayerX,
							 procedural_stage_config::kPlayerY};

	GeneratedTerrain terrain;
	terrain.seed = Seed::ForStage(game_seed, stage_index);
	terrain.grid = StageScaler::GridFor(stage_index);
	stage.terrain = terrain;

	std::vector<CellConfig> cells = TerrainGenerator::Generate(
		terrain.seed, stage.width, stage.height, terrain.grid);

	Random random(Seed::ForSpawns(terrain.seed));

	SpawnPlacer placer(stage.width, stage.height, cells);
	placer.KeepClear(stage.player_position,
					 procedural_stage_config::kMinSpawnDistance);

	int enemy_level = StageScaler::EnemyLevel(stage_index);
	int enemy_count = StageScaler::EnemyCount(stage_index);
	for (int i = 0; i < enemy_count; ++i)
		placer.Place(stage.spawns, SpawnType::kEnemy, enemy_level, random);

	for (int i = 0; i < procedural_stage_config::kAllyCount; ++i)
		placer.Place(stage.spawns, SpawnType::kAlly,
					 procedural_stage_config::kAllyLevel, random);

	int enemy_factories = std::min(
		procedural_stage_config::kMaxEnemyFactoryCount,
		procedural_stage_config::kBaseEnemyFactoryCount +
			stage_index / procedural_stage_config::kStagesPerEnemyFactory);
	for (int i = 0; i < enemy_factories; ++i)
		placer.Place(stage.spawns, SpawnType::kEnemyFactory, enemy_level,
					 random);

	for (int i = 0; i < procedural_stage_config::kAllyFactoryCount; ++i)
		placer.Place(stage.spawns, SpawnType::kAllyFactory,
					 procedural_stage_config::kAllyLevel, random);

	return stage;
}
