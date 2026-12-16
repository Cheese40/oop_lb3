#ifndef ABILITIES_IMPLEMENTATION_AOE_STRIKE_H_
#define ABILITIES_IMPLEMENTATION_AOE_STRIKE_H_

#include "abilities/abilities_config.h"
#include "abilities/upgradable_ability.h"

class Cell;
class Robot;

class AoeStrike : public UpgradableAbility {
private:
	int damage(const Robot& user) const;

public:
	explicit AoeStrike(int level = 0) : UpgradableAbility(level, max_level()) {}

	ActionResult Use(Robot& user, Coordinate target, GameGrid& grid,
					 ScreenCallback refresh_ui) const override;

	bool CanUseOn(const Robot& user, const Cell& cell) const override;

	AbilityType type() const override { return AbilityType::kAoeStrike; }
	int energy_cost() const override { return aoe_strike_config::kEnergyCost; }
	int upgrade_cost() const override {
		return level_ == max_level()
				   ? -1
				   : aoe_strike_config::kCostByLevel[level_ + 1];
	}
	int range() const override {
		return aoe_strike_config::kRangeByLevel[level_];
	}
	int max_level() const override { return aoe_strike_config::kMaxLevel; }
};

#endif