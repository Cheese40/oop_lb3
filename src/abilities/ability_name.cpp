#include "ability_name.h"

std::string AbilityName::Of(AbilityType type) {
	switch (type) {
		case AbilityType::kAoeStrike:
			return "aoe_strike";
		case AbilityType::kRangedStrike:
			return "ranged_strike";
		case AbilityType::kHeal:
			return "heal";
		case AbilityType::kTeleport:
			return "teleport";
		case AbilityType::kCount:
			return "";
	}
	return "";
}

AbilityType AbilityName::FromString(const std::string& name) {
	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		AbilityType type = static_cast<AbilityType>(i);
		if (Of(type) == name)
			return type;
	}
	return AbilityType::kCount;
}