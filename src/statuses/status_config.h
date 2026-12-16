#ifndef STATUSES_STATUS_CONFIG_H_
#define STATUSES_STATUS_CONFIG_H_

namespace slowdown_config {
constexpr int kTurns = 1;
}  // namespace slowdown_config

namespace burning_config {
constexpr int kTurns = 3;
constexpr int kBaseDamage = 10;
constexpr int kDamagePerLevel = 2;
}  // namespace burning_config

namespace shield_config {
constexpr int kBaseAmount = 15;
constexpr int kAmountPerLevel = 3;
constexpr float kMaxShieldPercent = 0.3f;
}  // namespace shield_config

#endif