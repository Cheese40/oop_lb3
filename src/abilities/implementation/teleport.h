#ifndef ABILITIES_IMPLEMENTATION_TELEPORT_H_
#define ABILITIES_IMPLEMENTATION_TELEPORT_H_

#include "abilities/abilities_config.h"
#include "abilities/upgradable_ability.h"

class Cell;
class Robot;

class Teleport : public UpgradableAbility {
public:
	explicit Teleport(int level = 0) : UpgradableAbility(level, max_level()) {}

	ActionResult Use(Robot& user, Coordinate target, GameGrid& grid,
					 ScreenCallback refresh_ui) const override;

	bool CanUseOn(const Robot& user, const Cell& cell) const override;

	AbilityType type() const override { return AbilityType::kTeleport; }
	int energy_cost() const override {
		return teleport_config::kEnergyCostByLevel[level_];
	}
	int upgrade_cost() const override {
		return level_ == max_level()
				   ? -1
				   : teleport_config::kCostByLevel[level_ + 1];
	}
	int range() const override {
		return teleport_config::kRangeByLevel[level_];
	}
	int max_level() const override { return teleport_config::kMaxLevel; }
};

#endif