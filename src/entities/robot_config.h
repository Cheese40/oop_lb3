#ifndef ENTITIES_ROBOT_CONFIG_H_
#define ENTITIES_ROBOT_CONFIG_H_

namespace robot_config {
// hp
constexpr int kBaseHp = 100;
constexpr int kHpPerLevel = 20;
constexpr float kHpRecoverPerStep = 0.15f;
constexpr float kHpPercentForHelpAlly = 0.6f;

// exp
constexpr int kBaseExp = 100;
constexpr int kExpPerLevel = 10;
constexpr int kBaseExpReward = 50;
constexpr int kExpRewardPerLevel = 5;
constexpr float kExpPerLevelPower = 1.5f;

// energy
constexpr int kBaseEnergy = 20;
constexpr int kEnergyForMove = 2;
constexpr int kEnergyForInteraction = 5;

// attack
constexpr int kBaseAttack = 10;
constexpr int kAttackPerLevel = 3;
constexpr float kHealPercent = 0.5f;

// move_points
constexpr int kBaseMovePoints = 25;

// view_range
constexpr int kBaseViewRange = 4;

// level
constexpr int kMaxLevel = 100;

// abilities
constexpr int kStartUpgradePoints = 3;
constexpr float kAbilityUseHpPercent = 0.4f;
constexpr float kAbilityUseChance = 0.6f;
}  // namespace robot_config

#endif