#ifndef ABILITIES_UPGRADABLE_ABILITY_H_
#define ABILITIES_UPGRADABLE_ABILITY_H_

#include "ability.h"

#include <algorithm>

class UpgradableAbility : public Ability {
protected:
	int level_ = 0;

	explicit UpgradableAbility(int level, int max_lvl) {
		level_ = std::clamp(level, 0, max_lvl);
	}

public:
	virtual int max_level() const = 0;
	virtual int upgrade_cost() const = 0;

	int level() const { return level_; }
	bool can_upgrade() const { return level_ < max_level(); }
	void upgrade() { ++level_; }
};

#endif