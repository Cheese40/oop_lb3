#ifndef ABILITIES_IMPLEMENTATION_HEAL_H_
#define ABILITIES_IMPLEMENTATION_HEAL_H_

#include "abilities/abilities_config.h"
#include "abilities/upgradable_ability.h"

class Cell;
class Robot;

class Heal : public UpgradableAbility {
private:
	int heal_amount(const Robot& user) const;

public:
	explicit Heal(int level = 0) : UpgradableAbility(level, max_level()) {}

	ActionResult Use(Robot& user, Coordinate target, GameGrid& grid,
					 ScreenCallback refresh_ui) const override;

	bool CanUseOn(const Robot& user, const Cell& cell) const override;

	AbilityType type() const override { return AbilityType::kHeal; }
	int energy_cost() const override { return heal_config::kEnergyCost; }
	int upgrade_cost() const override {
		return level_ == max_level() ? -1
									 : heal_config::kCostByLevel[level_ + 1];
	}
	int range() const override { return 0; }
	int max_level() const override { return heal_config::kMaxLevel; }
};

#endif