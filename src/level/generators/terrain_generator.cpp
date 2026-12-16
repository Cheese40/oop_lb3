#include "terrain_generator.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "game_grid/game_grid_config.h"
#include "types/random.h"

std::vector<CellConfig> TerrainGenerator::Generate(std::uint32_t seed,
												   int width, int height,
												   const GridConfig& config) {
	std::vector<CellConfig> cells;
	if (width <= 0 || height <= 0)
		return cells;

	Random random(seed);

	cells.reserve(static_cast<std::size_t>(width) *
				  static_cast<std::size_t>(height));

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			CellConfig cell;
			cell.position = {x, y};

			bool is_border =
				x == 0 || y == 0 || x == width - 1 || y == height - 1;
			bool is_impassable =
				!is_border && random.Chance(config.impassable_chance);
			cell.passable = !is_impassable;
			cell.move_cost =
				random.Int(config.min_move_cost, config.max_move_cost);

			cells.push_back(std::move(cell));
		}
	}

	std::vector<std::size_t> available;
	for (std::size_t i = 0; i < cells.size(); ++i)
		if (cells[i].passable.value_or(false))
			available.push_back(i);

	int target =
		static_cast<int>(available.size()) * config.status_percent / 100;

	for (int i = 0; i < target && !available.empty(); ++i) {
		std::size_t index = random.Index(available.size());
		CellConfig& cell = cells[available[index]];

		int status_count = random.Int(1, game_grid_config::kMaxStatusesOnCell);
		for (int n = 0; n < status_count; ++n) {
			StatusType type = static_cast<StatusType>(
				random.Int(0, static_cast<int>(StatusType::kCount) - 1));
			cell.statuses.push_back(type);
		}

		available[index] = available.back();
		available.pop_back();
	}

	return cells;
}

void TerrainGenerator::ApplyOverrides(
	std::vector<CellConfig>& cells, const std::vector<CellConfig>& overrides) {
	for (const CellConfig& overlay : overrides) {
		auto cell =
			std::find_if(cells.begin(), cells.end(),
						 [&overlay](const CellConfig& candidate) {
							 return candidate.position == overlay.position;
						 });
		if (cell == cells.end()) {
			cells.push_back(overlay);
			continue;
		}

		if (overlay.passable.has_value())
			cell->passable = overlay.passable;
		if (overlay.move_cost.has_value())
			cell->move_cost = overlay.move_cost;
		cell->statuses.insert(cell->statuses.end(), overlay.statuses.begin(),
							  overlay.statuses.end());
	}
}