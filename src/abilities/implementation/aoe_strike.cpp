#include "aoe_strike.h"

#include <vector>
#include <utility>

#include "entities/entity.h"
#include "entities/robot.h"
#include "game_grid/cell.h"
#include "game_grid/game_grid.h"
#include "graphics/animation_config.h"
#include "statuses/status_factory.h"

int AoeStrike::damage(const Robot& user) const {
	return user.attack_power() *
		   aoe_strike_config::kDamageMultiplierByLevel[level_] / 100;
}

ActionResult AoeStrike::Use(Robot& user, Coordinate /*target*/, GameGrid& grid,
							ScreenCallback refresh_ui) const {
	ActionResult result{true};

	Coordinate user_position = user.position();
	int max_range = range();
	int dmg = damage(user);

	for (int cur_range = 0; cur_range <= max_range; ++cur_range) {
		std::vector<Coordinate> ring_cells;
		for (const Coordinate& position : user_position.RingAt(cur_range)) {
			if (grid.is_pos_valid(position))
				ring_cells.push_back(position);
		}

		for (const Coordinate& position : ring_cells)
			grid.cell_mutable(position).set_active_ability(
				AbilityType::kAoeStrike);

		refresh_ui(animation_config::kAoeStrikeDelay);

		for (const Coordinate& position : ring_cells) {
			Cell& cell = grid.cell_mutable(position);
			if (!cell.has_enemy_of(user))
				continue;

			Entity* entity = cell.entity();
			entity->TakeDamage(dmg);
			if (!entity->is_alive()) {
				result.killed_entities.push_back(entity);
				grid.Remove(entity);
			} else if (auto* robot = dynamic_cast<Robot*>(entity)) {
				auto overload = StatusFactory::Create(
					StatusType::kOverload, user.level(), user.max_hp());
				if (overload)
					robot->statuses().Add(std::move(overload));
			}
		}

		refresh_ui(animation_config::kAoeStrikeDelay);

		for (const Coordinate& position : ring_cells)
			grid.cell_mutable(position).clear_active_ability();
	}
	return result;
}

bool AoeStrike::CanUseOn(const Robot& /*user*/, const Cell& /*cell*/) const {
	return true;
}