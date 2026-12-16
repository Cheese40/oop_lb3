#include "endless_stage_generator.h"

#include "level/generators/procedural_stage_builder.h"

EndlessStageGenerator::EndlessStageGenerator(std::uint32_t game_seed,
											 int start_index)
	: game_seed_(game_seed), index_(start_index) {}

std::optional<StageConfig> EndlessStageGenerator::NextStage() {
	return ProceduralStageBuilder::Build(game_seed_, index_++);
}
