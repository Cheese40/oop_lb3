#ifndef LEVEL_STAGE_SCALER_CONFIG_H_
#define LEVEL_STAGE_SCALER_CONFIG_H_

namespace stage_scaler_config {
constexpr int kBaseEnemyLevel = 1;
constexpr int kEnemyLevelStep = 2;

constexpr int kBaseEnemyCount = 3;
constexpr int kEnemyCountStep = 1;
constexpr int kMaxEnemyCount = 12;

constexpr int kBaseStatusPercent = 8;
constexpr int kStatusPercentStep = 3;
constexpr int kMaxStatusPercent = 35;

constexpr int kBaseImpassableChance = 15;
constexpr int kImpassableChanceStep = 2;
constexpr int kMaxImpassableChance = 35;
}  // namespace stage_scaler_config

#endif
