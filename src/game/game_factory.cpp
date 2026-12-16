#include "game_factory.h"

#include <utility>
#include <vector>

#include "game/game.h"
#include "game/game_factory_config.h"
#include "game/game_mode.h"
#include "game/game_snapshot.h"
#include "level/generators/endless_stage_generator.h"
#include "level/generators/fixed_stage_generator.h"
#include "level/generators/random_stage_generator.h"
#include "level/level_config.h"

std::unique_ptr<IGame> GameFactory::CreateFixed(const LevelConfig& level,
												std::uint32_t game_seed) {
	std::vector<StageConfig> stages = level.stages;
	LevelConfig saved_level = level;
	return std::make_unique<Game<FixedStageGenerator>>(
		FixedStageGenerator(std::move(stages)), game_seed, GameMode::kFixed,
		std::move(saved_level));
}

std::unique_ptr<IGame> GameFactory::CreateRandom(std::uint32_t game_seed) {
	LevelConfig level;
	level.name = "Random";
	return std::make_unique<
		Game<RandomStageGenerator<game_factory_config::kRandomStageCount>>>(
		RandomStageGenerator<game_factory_config::kRandomStageCount>(game_seed),
		game_seed, GameMode::kRandom, std::move(level));
}

std::unique_ptr<IGame> GameFactory::CreateEndless(std::uint32_t game_seed) {
	LevelConfig level;
	level.name = "Endless";
	return std::make_unique<Game<EndlessStageGenerator>>(
		EndlessStageGenerator(game_seed), game_seed, GameMode::kEndless,
		std::move(level));
}

std::unique_ptr<IGame> GameFactory::Restore(const GameSnapshot& snapshot) {
	switch (snapshot.mode) {
		case GameMode::kFixed:
			return Game<FixedStageGenerator>::CreateRestored(
				FixedStageGenerator(snapshot.level.stages,
									snapshot.stage_index + 1),
				snapshot);
		case GameMode::kRandom:
			return Game<
				RandomStageGenerator<game_factory_config::kRandomStageCount>>::
				CreateRestored(
					RandomStageGenerator<
						game_factory_config::kRandomStageCount>(
						snapshot.game_seed, snapshot.stage_index + 1),
					snapshot);
		case GameMode::kEndless:
			return Game<EndlessStageGenerator>::CreateRestored(
				EndlessStageGenerator(snapshot.game_seed,
									  snapshot.stage_index + 1),
				snapshot);
		case GameMode::kCount:
			return nullptr;
	}
	return nullptr;
}
