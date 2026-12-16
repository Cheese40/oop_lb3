#ifndef ABILITIES_ABILITY_FACTORY_H_
#define ABILITIES_ABILITY_FACTORY_H_

#include <memory>

#include "ability.h"

class AbilityFactory {
public:
	static std::unique_ptr<Ability> Create(AbilityType type);
	static std::unique_ptr<Ability> Create(AbilityType type, int level);
	static int MaxLevel(AbilityType type);
	static int LearnCost(AbilityType type);
};

#endif