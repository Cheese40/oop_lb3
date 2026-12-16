#ifndef ABILITIES_ABILITIES_CONFIG_H_
#define ABILITIES_ABILITIES_CONFIG_H_

#include <array>
#include <vector>

#include "types/types.h"

namespace aoe_strike_config {
constexpr int kMaxLevel = 4;
constexpr int kEnergyCost = 13;

constexpr std::array<int, kMaxLevel + 1> kRangeByLevel = {1, 2, 2, 2, 3};
constexpr std::array<int, kMaxLevel + 1> kDamageMultiplierByLevel = {
	100, 100, 125, 150, 150};
constexpr std::array<int, kMaxLevel + 1> kCostByLevel = {2, 3, 5, 8, 20};
}  // namespace aoe_strike_config

namespace ranged_strike_config {
constexpr int kMaxLevel = 4;
constexpr int kEnergyCost = 10;

constexpr std::array<int, kMaxLevel + 1> kRangeByLevel = {2, 2, 3, 3, 4};
constexpr std::array<int, kMaxLevel + 1> kDamageMultiplierByLevel = {
	150, 170, 170, 180, 180};
constexpr std::array<int, kMaxLevel + 1> kCostByLevel = {2, 3, 5, 8, 20};
}  // namespace ranged_strike_config

namespace heal_config {
constexpr int kMaxLevel = 3;
constexpr int kEnergyCost = 12;

constexpr std::array<int, kMaxLevel + 1> kHealMultiplierByLevel = {150, 165,
																   180, 200};
constexpr std::array<int, kMaxLevel + 1> kCostByLevel = {3, 5, 9, 15};
}  // namespace heal_config

namespace teleport_config {
constexpr int kMaxLevel = 3;

constexpr std::array<int, kMaxLevel + 1> kEnergyCostByLevel = {20, 18, 18, 15};
constexpr std::array<int, kMaxLevel + 1> kRangeByLevel = {3, 3, 4, 4};
constexpr std::array<int, kMaxLevel + 1> kCostByLevel = {3, 5, 9, 20};
}  // namespace teleport_config

namespace ability_sets {
inline const std::vector<AbilityType> kPlayerAbilities = {
	AbilityType::kAoeStrike, AbilityType::kRangedStrike, AbilityType::kHeal,
	AbilityType::kTeleport};
inline const std::vector<AbilityType> kNpcAbilities = {AbilityType::kHeal,
													   AbilityType::kTeleport};
}  // namespace ability_sets

#endif