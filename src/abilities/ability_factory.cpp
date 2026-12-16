#include "ability_factory.h"

#include "abilities_config.h"
#include "implementation/aoe_strike.h"
#include "implementation/heal.h"
#include "implementation/ranged_strike.h"
#include "implementation/teleport.h"

std::unique_ptr<Ability> AbilityFactory::Create(AbilityType type) {
	return Create(type, 0);
}

std::unique_ptr<Ability> AbilityFactory::Create(AbilityType type, int level) {
	switch (type) {
		case AbilityType::kAoeStrike:
			return std::make_unique<AoeStrike>(level);
		case AbilityType::kRangedStrike:
			return std::make_unique<RangedStrike>(level);
		case AbilityType::kHeal:
			return std::make_unique<Heal>(level);
		case AbilityType::kTeleport:
			return std::make_unique<Teleport>(level);
		case AbilityType::kCount:
			return nullptr;
	}
	return nullptr;
}

int AbilityFactory::MaxLevel(AbilityType type) {
	switch (type) {
		case AbilityType::kAoeStrike:
			return aoe_strike_config::kMaxLevel;
		case AbilityType::kRangedStrike:
			return ranged_strike_config::kMaxLevel;
		case AbilityType::kHeal:
			return heal_config::kMaxLevel;
		case AbilityType::kTeleport:
			return teleport_config::kMaxLevel;
		case AbilityType::kCount:
			return -1;
	}
	return -1;
}

int AbilityFactory::LearnCost(AbilityType type) {
	switch (type) {
		case AbilityType::kAoeStrike:
			return aoe_strike_config::kCostByLevel[0];
		case AbilityType::kRangedStrike:
			return ranged_strike_config::kCostByLevel[0];
		case AbilityType::kHeal:
			return heal_config::kCostByLevel[0];
		case AbilityType::kTeleport:
			return teleport_config::kCostByLevel[0];
		default:
			return -1;
	}
}