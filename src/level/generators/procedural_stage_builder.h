#ifndef LEVEL_GENERATORS_PROCEDURAL_STAGE_BUILDER_H_
#define LEVEL_GENERATORS_PROCEDURAL_STAGE_BUILDER_H_

#include <cstdint>

#include "level/stage_config.h"

class ProceduralStageBuilder {
public:
	static StageConfig Build(std::uint32_t game_seed, int stage_index);
};

#endif
