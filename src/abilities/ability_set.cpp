#include "ability_set.h"

#include <algorithm>

#include "abilities/ability_factory.h"
#include "abilities/upgradable_ability.h"

bool AbilitySet::Learn(AbilityType type) {
	if (!can_learn(type))
		return false;

	int cost = AbilityFactory::LearnCost(type);
	if (cost < 0)
		return false;

	if (!points_.Spend(cost))
		return false;

	auto new_ability = AbilityFactory::Create(type);
	if (new_ability == nullptr) {
		points_.Change(cost);
		return false;
	}

	abilities_.push_back(std::move(new_ability));
	return true;
}

bool AbilitySet::Add(std::unique_ptr<Ability> ability) {
	if (!ability)
		return false;
	if (std::find(allowed_.begin(), allowed_.end(), ability->type()) ==
		allowed_.end())
		return false;
	if (has(ability->type()))
		return false;
	abilities_.push_back(std::move(ability));
	return true;
}

bool AbilitySet::Upgrade(AbilityType type) {
	Ability* found = get_mutable(type);
	if (found == nullptr)
		return false;

	UpgradableAbility* ability = dynamic_cast<UpgradableAbility*>(found);
	if (ability == nullptr || !ability->can_upgrade())
		return false;

	if (!points_.Spend(ability->upgrade_cost()))
		return false;

	ability->upgrade();
	return true;
}

bool AbilitySet::has(AbilityType type) const {
	return get(type) != nullptr;
}

bool AbilitySet::can_learn(AbilityType type) const {
	if (has(type))
		return false;
	if (std::find(allowed_.begin(), allowed_.end(), type) == allowed_.end())
		return false;
	return points_.can_spend(AbilityFactory::LearnCost(type));
}

bool AbilitySet::can_upgrade(AbilityType type) const {
	const Ability* found = get(type);
	if (found == nullptr)
		return false;

	const UpgradableAbility* ability =
		dynamic_cast<const UpgradableAbility*>(found);
	if (ability == nullptr || !ability->can_upgrade())
		return false;

	return points_.can_spend(ability->upgrade_cost());
}

int AbilitySet::next_cost(AbilityType type) const {
	const Ability* found = get(type);

	if (found == nullptr) {
		if (std::find(allowed_.begin(), allowed_.end(), type) == allowed_.end())
			return -1;
		return AbilityFactory::LearnCost(type);
	}

	const UpgradableAbility* ability =
		dynamic_cast<const UpgradableAbility*>(found);
	if (ability == nullptr || !ability->can_upgrade())
		return -1;

	return ability->upgrade_cost();
}

std::vector<AbilityType> AbilitySet::available_to_learn() const {
	std::vector<AbilityType> result;
	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		AbilityType type = static_cast<AbilityType>(i);
		if (can_learn(type))
			result.push_back(type);
	}
	return result;
}

std::vector<AbilityType> AbilitySet::available_to_upgrade() const {
	std::vector<AbilityType> result;
	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		AbilityType type = static_cast<AbilityType>(i);
		if (can_upgrade(type))
			result.push_back(type);
	}
	return result;
}

Ability* AbilitySet::get_mutable(AbilityType type) {
	for (auto& a : abilities_)
		if (a->type() == type)
			return a.get();
	return nullptr;
}

const Ability* AbilitySet::get(AbilityType type) const {
	for (const auto& a : abilities_)
		if (a->type() == type)
			return a.get();
	return nullptr;
}

int AbilitySet::level(AbilityType type) const {
	const Ability* found = get(type);
	if (found == nullptr)
		return -1;
	const auto* up = dynamic_cast<const UpgradableAbility*>(found);
	return up ? up->level() : 0;
}