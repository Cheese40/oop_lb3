#include "game_grid.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "entities/entity.h"
#include "game_grid_config.h"

namespace {
int ClampWidth(int width) {
	return std::clamp(width, game_grid_config::kMinWidth,
					  game_grid_config::kMaxWidth);
}

int ClampHeight(int height) {
	return std::clamp(height, game_grid_config::kMinHeight,
					  game_grid_config::kMaxHeight);
}
}  // namespace

GameGrid::GameGrid(Random& random) : random_(random) {
	grid_.assign(1, std::vector<Cell>(1));
}

void GameGrid::Reset(int width, int height, bool default_passable,
					 int default_move_cost,
					 const std::vector<CellConfig>& cells) {
	width_ = ClampWidth(width);
	height_ = ClampHeight(height);

	grid_.clear();
	grid_.reserve(static_cast<std::size_t>(height_));
	for (int y = 0; y < height_; ++y) {
		std::vector<Cell> row;
		row.reserve(static_cast<std::size_t>(width_));
		for (int x = 0; x < width_; ++x)
			row.emplace_back(Coordinate{x, y}, !default_passable,
							 std::max(0, default_move_cost));
		grid_.push_back(std::move(row));
	}

	for (const CellConfig& cell : cells) {
		if (!is_pos_valid(cell.position))
			continue;

		Cell& target = grid_.at(static_cast<std::size_t>(cell.position.y))
						   .at(static_cast<std::size_t>(cell.position.x));

		if (cell.passable.has_value())
			target.set_passability(*cell.passable);
		if (cell.move_cost.has_value())
			target.set_move_cost(std::max(0, *cell.move_cost));
		for (StatusType type : cell.statuses)
			target.AddStatus(type);
	}
}

void GameGrid::UpdateCellStatuses(Coordinate center) {
	const int radius = game_grid_config::kStatusUpdateRadius;
	int min_x = std::max(0, center.x - radius);
	int max_x = std::min(width_ - 1, center.x + radius);
	int min_y = std::max(0, center.y - radius);
	int max_y = std::min(height_ - 1, center.y + radius);

	int total = 0;
	int with_statuses = 0;
	std::vector<Cell*> available;

	for (int y = min_y; y <= max_y; ++y) {
		for (int x = min_x; x <= max_x; ++x) {
			Cell& grid_cell = grid_[y][x];
			if (!grid_cell.is_available())
				continue;

			++total;

			if (grid_cell.has_statuses()) {
				if (random_.Chance(game_grid_config::kStatusDisappearChance))
					grid_cell.RemoveRandomStatus(random_);
				if (grid_cell.has_statuses())
					++with_statuses;
			}

			if (grid_cell.statuses().size() <
				game_grid_config::kMaxStatusesOnCell)
				available.push_back(&grid_cell);
		}
	}

	int target = total * game_grid_config::kStatusTargetPercent / 100;
	int to_add = target - with_statuses;

	for (int i = 0; i < to_add && !available.empty(); ++i) {
		std::size_t rand_index = random_.Index(available.size());
		Cell* cell = available[rand_index];
		StatusType type = static_cast<StatusType>(
			random_.Int(0, static_cast<int>(StatusType::kCount) - 1));
		cell->AddStatus(type);
		if (cell->statuses().size() >= game_grid_config::kMaxStatusesOnCell) {
			available[rand_index] = available.back();
			available.pop_back();
		}
	}
}

const Cell& GameGrid::cell(Coordinate pos) const {
	if (!is_pos_valid(pos))
		return kEmptyCell;
	return grid_.at(pos.y).at(pos.x);
}

Cell& GameGrid::cell_mutable(Coordinate pos) {
	return grid_.at(pos.y).at(pos.x);
}

void GameGrid::Place(Entity* entity) {
	if (!entity)
		return;
	int size = entity->size();
	Coordinate pos = entity->position();
	if (!is_area_available(pos, size, size))
		return;
	for (int dy = 0; dy < size; ++dy)
		for (int dx = 0; dx < size; ++dx)
			grid_.at(pos.y + dy).at(pos.x + dx).set_entity(entity);
}

void GameGrid::Remove(Entity* entity) {
	int size = entity->size();
	Coordinate pos = entity->position();
	for (int dy = 0; dy < size; ++dy) {
		for (int dx = 0; dx < size; ++dx) {
			Coordinate cur_pos = pos.Shifted(dx, dy);
			if (!is_pos_valid(cur_pos))
				continue;
			Cell& grid_cell = grid_.at(cur_pos.y).at(cur_pos.x);
			if (grid_cell.entity() == entity)
				grid_cell.set_entity(nullptr);
		}
	}
}

bool GameGrid::is_pos_valid(Coordinate pos) const {
	return pos.x >= 0 && pos.x < width_ && pos.y >= 0 && pos.y < height_;
}

bool GameGrid::is_area_valid(Coordinate pos, int width, int height) const {
	if (width < 1 || height < 1)
		return false;
	return is_pos_valid(pos) &&
		   is_pos_valid(pos.Shifted(width - 1, height - 1));
}

bool GameGrid::is_pos_available(Coordinate pos) const {
	if (!is_pos_valid(pos))
		return false;
	const Cell& target = cell(pos);
	return target.is_available();
}

bool GameGrid::is_area_available(Coordinate pos, int width, int height) const {
	if (!is_area_valid(pos, width, height))
		return false;
	for (int dy = 0; dy < height; dy++)
		for (int dx = 0; dx < width; dx++)
			if (!is_pos_available(pos.Shifted(dx, dy)))
				return false;
	return true;
}

void GameGrid::set_passability(Coordinate pos, bool state) {
	if (is_pos_valid(pos)) {
		grid_.at(pos.y).at(pos.x).set_passability(state);
	}
}
