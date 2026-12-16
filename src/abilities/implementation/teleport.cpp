#include "teleport.h"

#include <vector>

#include "entities/robot.h"
#include "game_grid/cell.h"
#include "game_grid/game_grid.h"
#include "graphics/animation_config.h"

ActionResult Teleport::Use(Robot& user, Coordinate target, GameGrid& grid,
						   ScreenCallback refresh_ui) const {
	if (!grid.is_pos_valid(target))
		return {false};

	const Cell& target_cell = grid.cell(target);
	if (!CanUseOn(user, target_cell))
		return {false};

	Coordinate start_position = user.position();
	std::vector<Coordinate> path = start_position.PathTo(target);

	grid.Remove(&user);

	Coordinate previous = start_position;
	grid.cell_mutable(start_position)
		.set_active_ability(AbilityType::kTeleport);
	refresh_ui(animation_config::kTeleportDelay);
	for (const Coordinate& position : path) {
		user.SetPosition(position);
		grid.cell_mutable(position).set_active_ability(AbilityType::kTeleport);
		refresh_ui(animation_config::kTeleportDelay);

		grid.cell_mutable(previous).clear_active_ability();
		previous = position;
	}
	refresh_ui(animation_config::kTeleportDelay);
	grid.cell_mutable(previous).clear_active_ability();
	grid.Place(&user);
	return {true};
}

bool Teleport::CanUseOn(const Robot& user, const Cell& cell) const {
	int dist = user.position().DistanceTo(cell.position());
	if (!(0 < dist && dist <= range()))
		return false;
	return cell.is_available();
}