#include "stage_scaler.h"

#include <algorithm>

#include "entities/robot_config.h"
#include "level/stage_scaler_config.h"

int StageScaler::EnemyLevel(int stage_index) {
	int index = std::max(0, stage_index);
	return std::min(robot_config::kMaxLevel,
					stage_scaler_config::kBaseEnemyLevel +
						index * stage_scaler_config::kEnemyLevelStep);
}

int StageScaler::EnemyCount(int stage_index) {
	int index = std::max(0, stage_index);
	return std::min(stage_scaler_config::kMaxEnemyCount,
					stage_scaler_config::kBaseEnemyCount +
						index * stage_scaler_config::kEnemyCountStep);
}

int StageScaler::StatusPercent(int stage_index) {
	int index = std::max(0, stage_index);
	return std::min(stage_scaler_config::kMaxStatusPercent,
					stage_scaler_config::kBaseStatusPercent +
						index * stage_scaler_config::kStatusPercentStep);
}

int StageScaler::ImpassableChance(int stage_index) {
	int index = std::max(0, stage_index);
	return std::min(stage_scaler_config::kMaxImpassableChance,
					stage_scaler_config::kBaseImpassableChance +
						index * stage_scaler_config::kImpassableChanceStep);
}

GridConfig StageScaler::GridFor(int stage_index) {
	GridConfig grid;
	grid.impassable_chance = ImpassableChance(stage_index);
	grid.status_percent = StatusPercent(stage_index);
	return grid;
}
