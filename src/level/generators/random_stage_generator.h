#ifndef LEVEL_GENERATORS_RANDOM_STAGE_GENERATOR_H_
#define LEVEL_GENERATORS_RANDOM_STAGE_GENERATOR_H_

#include <cstdint>
#include <optional>

#include "level/generators/procedural_stage_builder.h"
#include "level/stage_config.h"

template <int kMaxStages>
class RandomStageGenerator {
	static_assert(kMaxStages > 0);

private:
	std::uint32_t game_seed_;
	int index_ = 0;

public:
	explicit RandomStageGenerator(std::uint32_t game_seed, int start_index = 0)
		: game_seed_(game_seed), index_(start_index) {}

	int stage_count() const { return kMaxStages; }

	std::optional<StageConfig> NextStage() {
		if (index_ >= kMaxStages)
			return std::nullopt;
		return ProceduralStageBuilder::Build(game_seed_, index_++);
	}
};

#endif
