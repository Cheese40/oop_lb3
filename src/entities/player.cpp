#include "player.h"

#include <algorithm>
#include <cstddef>

#include "abilities/abilities_config.h"

Player::Player(int start_level, Coordinate pos, int grid_width, int grid_height)
	: Robot(start_level, pos, false, ability_sets::kPlayerAbilities),
	  grid_width_(grid_width),
	  grid_height_(grid_height),
	  explored_map_(grid_height, std::vector<bool>(grid_width, false)) {
	UpdateExploredMap();
}

void Player::UpdateExploredMap() {
	if (grid_width_ < 1 || grid_height_ < 1)
		return;

	Coordinate cur_pos = position();

	int min_x = std::clamp(cur_pos.x - view_range_, 0, grid_width_ - 1);
	int max_x = std::clamp(cur_pos.x + view_range_, 0, grid_width_ - 1);
	int min_y = std::clamp(cur_pos.y - view_range_, 0, grid_height_ - 1);
	int max_y = std::clamp(cur_pos.y + view_range_, 0, grid_height_ - 1);

	for (int y = min_y; y <= max_y; ++y)
		for (int x = min_x; x <= max_x; ++x)
			if (Robot::can_see({x, y}))
				explored_map_[y][x] = true;
}

bool Player::RestoreExploration(const std::vector<std::vector<bool>>& explored,
								bool hidden) {
	if (static_cast<int>(explored.size()) != grid_height_)
		return false;
	for (const std::vector<bool>& row : explored)
		if (static_cast<int>(row.size()) != grid_width_)
			return false;
	explored_map_ = explored;
	is_map_hidden_ = hidden;
	return true;
}

bool Player::has_explored(Coordinate pos) const {
	if (0 <= pos.x && pos.x < grid_width_ && 0 <= pos.y && pos.y < grid_height_)
		return explored_map_[pos.y][pos.x];
	return false;
}

ActionResult Player::Move(int dx, int dy, const Cell& target_cell) {
	Coordinate old_pos = position();

	ActionResult result = Robot::Move(dx, dy, target_cell);
	if (!result.success)
		return result;

	Coordinate new_pos = position();
	if (old_pos == new_pos)
		return result;

	UpdateExploredMap();

	return result;
}

void Player::SetPosition(Coordinate pos) {
	Entity::SetPosition(pos);
	UpdateExploredMap();
}

void Player::ResetExploration(Coordinate pos, int grid_width, int grid_height) {
	grid_width_ = std::max(1, grid_width);
	grid_height_ = std::max(1, grid_height);
	explored_map_.assign(
		static_cast<std::size_t>(grid_height_),
		std::vector<bool>(static_cast<std::size_t>(grid_width_), false));
	SetPosition(pos);
}