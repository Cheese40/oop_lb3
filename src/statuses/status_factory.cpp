#include "statuses/status_factory.h"

#include <cmath>

#include "entities/robot.h"
#include "statuses/implementation/burning_status.h"
#include "statuses/implementation/overload_status.h"
#include "statuses/implementation/shield_status.h"
#include "statuses/implementation/slowdown_status.h"
#include "statuses/status_config.h"

std::unique_ptr<Status> StatusFactory::Create(StatusType type, int level,
											  int max_hp) {
	if (level < 0 || level > Robot::kMaxLevel)
		return nullptr;

	switch (type) {
		case StatusType::kSlowdown:
			return std::make_unique<SlowdownStatus>(slowdown_config::kTurns);
		case StatusType::kOverload:
			return std::make_unique<OverloadStatus>();
		case StatusType::kBurning: {
			int damage = burning_config::kBaseDamage +
						 burning_config::kDamagePerLevel * level;
			return std::make_unique<BurningStatus>(burning_config::kTurns,
												   damage);
		}
		case StatusType::kShield: {
			int amount = shield_config::kBaseAmount +
						 shield_config::kAmountPerLevel * level;
			return std::make_unique<ShieldStatus>(amount, max_hp);
		}
		case StatusType::kCount:
			return nullptr;
	}
	return nullptr;
}

std::unique_ptr<Status> StatusFactory::FromSnapshot(
	const StatusSnapshot& snapshot, int max_hp) {
	switch (snapshot.type) {
		case StatusType::kSlowdown:
			if (snapshot.turns_left <= 0)
				return nullptr;
			return std::make_unique<SlowdownStatus>(snapshot.turns_left);
		case StatusType::kOverload:
			if (!snapshot.active)
				return nullptr;
			return std::make_unique<OverloadStatus>(snapshot.active);
		case StatusType::kBurning:
			if (snapshot.turns_left <= 0 || snapshot.damage_per_turn <= 0)
				return nullptr;
			return std::make_unique<BurningStatus>(snapshot.turns_left,
												   snapshot.damage_per_turn);
		case StatusType::kShield: {
			if (snapshot.remaining <= 0 || max_hp <= 0)
				return nullptr;
			int cap = static_cast<int>(
				std::round(max_hp * shield_config::kMaxShieldPercent));
			if (snapshot.remaining > cap)
				return nullptr;
			return std::make_unique<ShieldStatus>(snapshot.remaining, max_hp);
		}
		case StatusType::kCount:
			return nullptr;
	}
	return nullptr;
}
