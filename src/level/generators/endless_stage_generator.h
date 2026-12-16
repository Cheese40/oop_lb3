#ifndef LEVEL_GENERATORS_ENDLESS_STAGE_GENERATOR_H_
#define LEVEL_GENERATORS_ENDLESS_STAGE_GENERATOR_H_

#include <cstdint>
#include <optional>

#include "level/stage_config.h"

class EndlessStageGenerator {
private:
	std::uint32_t game_seed_;
	int index_ = 0;

public:
	explicit EndlessStageGenerator(std::uint32_t game_seed,
								   int start_index = 0);

	int stage_count() const { return -1; }
	std::optional<StageConfig> NextStage();
};

#endif
