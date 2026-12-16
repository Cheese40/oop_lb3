#ifndef ABILITIES_ABILITY_SET_H_
#define ABILITIES_ABILITY_SET_H_

#include <memory>
#include <vector>
#include <utility>

#include "ability.h"
#include "entities/robot_config.h"
#include "upgrade_points.h"

class AbilitySet {
private:
	std::vector<std::unique_ptr<Ability>> abilities_;
	UpgradePoints points_{robot_config::kStartUpgradePoints};
	std::vector<AbilityType> allowed_;

	Ability* get_mutable(AbilityType type);

public:
	explicit AbilitySet(std::vector<AbilityType> allowed)
		: allowed_(std::move(allowed)) {}

	bool Learn(AbilityType type);
	bool Add(std::unique_ptr<Ability> ability);
	void Clear() { abilities_.clear(); }
	bool Upgrade(AbilityType type);

	bool has(AbilityType type) const;
	bool can_learn(AbilityType type) const;
	bool can_upgrade(AbilityType type) const;

	int next_cost(AbilityType type) const;

	std::vector<AbilityType> available_to_learn() const;
	std::vector<AbilityType> available_to_upgrade() const;

	const Ability* get(AbilityType type) const;
	const std::vector<std::unique_ptr<Ability>>& all() const {
		return abilities_;
	}

	int level(AbilityType type) const;
	int points() const { return points_.value(); }
	void change_points(int amount) { points_.Change(amount); }
};

#endif