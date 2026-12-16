#ifndef LEVEL_GENERATORS_FIXED_STAGE_GENERATOR_H_
#define LEVEL_GENERATORS_FIXED_STAGE_GENERATOR_H_

#include <optional>
#include <vector>

#include "level/stage_config.h"

class FixedStageGenerator {
private:
	std::vector<StageConfig> stages_;
	int index_ = 0;

public:
	explicit FixedStageGenerator(std::vector<StageConfig> stages,
								 int start_index = 0);

	int stage_count() const { return static_cast<int>(stages_.size()); }
	std::optional<StageConfig> NextStage();
};

#endif
