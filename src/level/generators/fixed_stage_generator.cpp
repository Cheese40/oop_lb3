#include "fixed_stage_generator.h"

#include <cstddef>
#include <utility>

FixedStageGenerator::FixedStageGenerator(std::vector<StageConfig> stages,
										 int start_index)
	: stages_(std::move(stages)), index_(start_index) {}

std::optional<StageConfig> FixedStageGenerator::NextStage() {
	if (index_ < 0 || index_ >= stage_count())
		return std::nullopt;
	return stages_[static_cast<std::size_t>(index_++)];
}
