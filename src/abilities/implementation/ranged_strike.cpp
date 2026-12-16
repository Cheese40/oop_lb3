#include "ranged_strike.h"

#include <vector>
#include <utility>

#include "entities/entity.h"
#include "entities/robot.h"
#include "game_grid/cell.h"
#include "game_grid/game_grid.h"
#include "graphics/animation_config.h"
#include "statuses/status_factory.h"

int RangedStrike::damage(const Robot& user) const {
	return user.attack_power() *
		   ranged_strike_config::kDamageMultiplierByLevel[level_] / 100;
}

ActionResult RangedStrike::Use(Robot& user, Coordinate target, GameGrid& grid,
							   ScreenCallback refresh_ui) const {
	if (!grid.is_pos_valid(target))
		return {false};

	const Cell& target_cell = grid.cell(target);
	if (!CanUseOn(user, target_cell))
		return {false};

	std::vector<Coordinate> path = user.position().PathTo(target);

	for (const Coordinate& position : path) {
		grid.cell_mutable(position).set_active_ability(
			AbilityType::kRangedStrike);
		refresh_ui(animation_config::kRangedStrikeDelay);
	}

	for (const Coordinate& position : path) {
		grid.cell_mutable(position).clear_active_ability();
		refresh_ui(animation_config::kRangedStrikeDelay);
	}

	Entity* entity = target_cell.entity();

	entity->TakeDamage(damage(user));
	if (!entity->is_alive())
		return {true, {entity}};

	if (auto* robot = dynamic_cast<Robot*>(entity)) {
		auto burning = StatusFactory::Create(StatusType::kBurning, user.level(),
											 user.max_hp());
		if (burning)
			robot->statuses().Add(std::move(burning));
	}
	return {true};
}

bool RangedStrike::CanUseOn(const Robot& user, const Cell& cell) const {
	if (user.position().DistanceTo(cell.position()) > range())
		return false;
	return cell.has_enemy_of(user);
}