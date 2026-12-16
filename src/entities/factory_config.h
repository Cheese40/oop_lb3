#ifndef ENTITIES_FACTORY_CONFIG_H_
#define ENTITIES_FACTORY_CONFIG_H_

namespace factory_config {
// hp
constexpr int kBaseHp = 250;
constexpr int kHpPerLevel = 50;
constexpr float kHpRecoverPerStep = 0.1f;

// exp
constexpr int kBaseExpReward = 100;
constexpr int kExpRewardPerLevel = 10;

// size
constexpr int kSize = 2;

// spawn
constexpr int kBaseTurnForSpawn = 5;

// level
constexpr int kMaxLevel = 100;
}  // namespace factory_config

#endif