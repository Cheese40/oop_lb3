#ifndef LEVEL_STAGE_SCALER_H_
#define LEVEL_STAGE_SCALER_H_

#include "level/stage_config.h"

class StageScaler {
public:
	static int EnemyLevel(int stage_index);
	static int EnemyCount(int stage_index);
	static int StatusPercent(int stage_index);
	static int ImpassableChance(int stage_index);
	static GridConfig GridFor(int stage_index);
};

#endif
