#ifndef GAME_GRID_GAME_GRID_CONFIG_H_
#define GAME_GRID_GAME_GRID_CONFIG_H_

namespace game_grid_config {
constexpr int kBaseSize = 10;

constexpr int kMinWidth = 1;
constexpr int kMaxWidth = 1000;
constexpr int kMinHeight = 1;
constexpr int kMaxHeight = 1000;

constexpr int kImpassableCellChance = 15;
constexpr int kMinMoveCost = 3;
constexpr int kMaxMoveCost = 15;

constexpr int kMaxStatusesOnCell = 2;

constexpr int kStatusUpdateRadius = 20;
constexpr int kStatusDisappearChance = 5;
constexpr int kStatusTargetPercent = 8;
}  // namespace game_grid_config

#endif