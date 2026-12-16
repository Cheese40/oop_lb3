#ifndef LEVEL_LEVEL_CONFIG_H_
#define LEVEL_LEVEL_CONFIG_H_

#include <string>
#include <vector>

#include "level/stage_config.h"

struct LevelConfig {
	std::string name;
	std::vector<StageConfig> stages;
};

#endif