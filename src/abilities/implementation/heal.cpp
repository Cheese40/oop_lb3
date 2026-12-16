#include "heal.h"

#include <memory>

#include "entities/robot.h"
#include "game_grid/cell.h"
#include "game_grid/game_grid.h"
#include "graphics/animation_config.h"
#include "statuses/implementation/shield_status.h"

int Heal::heal_amount(const Robot& user) const {
	return user.attack_power() * heal_config::kHealMultiplierByLevel[level_] /
		   100;
}

ActionResult Heal::Use(Robot& user, Coordinate /*target*/, GameGrid& grid,
					   ScreenCallback refresh_ui) const {
	Coordinate user_position = user.position();
	if (!CanUseOn(user, grid.cell(user_position)))
		return {false};
	grid.cell_mutable(user_position).set_active_ability(AbilityType::kHeal);
	refresh_ui(animation_config::kHealDelay);

	int amount = heal_amount(user);
	int healed = user.Heal(amount);
	int overflow = amount - healed;

	if (overflow > 0) {
		Status* existing = user.statuses().get(StatusType::kShield);
		if (auto* shield = dynamic_cast<ShieldStatus*>(existing))
			shield->RaiseTo(overflow);
		else
			user.statuses().Add(
				std::make_unique<ShieldStatus>(overflow, user.max_hp()));
	}
	refresh_ui(animation_config::kHealDelay);
	grid.cell_mutable(user_position).clear_active_ability();
	return {true};
}

bool Heal::CanUseOn(const Robot& user, const Cell& /*cell*/) const {
	if (user.hp() < user.max_hp())
		return true;

	const Status* existing = user.statuses().get(StatusType::kShield);
	auto* shield = dynamic_cast<const ShieldStatus*>(existing);
	if (shield == nullptr)
		return true;

	return shield->can_raise_to(heal_amount(user));
}