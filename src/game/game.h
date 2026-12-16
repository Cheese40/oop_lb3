#ifndef GAME_GAME_H_
#define GAME_GAME_H_

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "command_executor/command.h"
#include "command_executor/command_executor.h"
#include "entities/player.h"
#include "game/game_mode.h"
#include "game/game_outcome.h"
#include "game/game_snapshot.h"
#include "game/igame.h"
#include "level/stage_config.h"
#include "types/random.h"
#include "types/types.h"
#include "world/turn_manager.h"
#include "world/world.h"

template <typename StageGenerator>
class Game : public IGame {
private:
	std::uint32_t game_seed_;
	Random random_;
	World world_;
	TurnManager turn_manager_;
	StageGenerator generator_;
	GameOutcome outcome_ = GameOutcome::kPlaying;
	int stage_index_ = -1;
	bool stage_loaded_ = false;
	GameMode mode_ = GameMode::kFixed;
	LevelConfig level_;

	bool LoadNextStage() {
		std::optional<StageConfig> stage = generator_.NextStage();
		if (!stage)
			return false;
		if (!world_.LoadStage(*stage).success) {
			outcome_ = GameOutcome::kLost;
			return false;
		}
		++stage_index_;
		stage_loaded_ = true;
		return true;
	}

	Game(StageGenerator generator, const GameSnapshot& snapshot)
		: game_seed_(snapshot.game_seed),
		  random_(snapshot.game_seed),
		  world_(random_),
		  generator_(std::move(generator)),
		  mode_(snapshot.mode),
		  level_(snapshot.level) {
		if (!random_.LoadState(snapshot.random_state))
			return;

		std::string error;
		if (!world_.Restore(snapshot.world, error))
			return;

		stage_index_ = snapshot.stage_index;
		stage_loaded_ = true;
	}

public:
	Game(StageGenerator generator, std::uint32_t game_seed, GameMode mode,
		 LevelConfig level)
		: game_seed_(game_seed),
		  random_(game_seed),
		  world_(random_),
		  generator_(std::move(generator)),
		  mode_(mode),
		  level_(std::move(level)) {
		if (!LoadNextStage() && outcome_ == GameOutcome::kPlaying)
			outcome_ = GameOutcome::kLost;
	}

	static std::unique_ptr<Game> CreateRestored(StageGenerator generator,
												const GameSnapshot& snapshot) {
		auto game =
			std::unique_ptr<Game>(new Game(std::move(generator), snapshot));
		if (!game->stage_loaded_)
			return nullptr;
		return game;
	}

	World& world() override { return world_; }
	const World& world() const override { return world_; }
	bool has_stage() const override { return stage_loaded_; }
	int stage_index() const override { return stage_index_; }
	int stage_count() const override { return generator_.stage_count(); }
	GameOutcome outcome() const override { return outcome_; }
	std::uint32_t game_seed() const override { return game_seed_; }
	GameMode mode() const override { return mode_; }
	std::string random_state() const override { return random_.SaveState(); }
	const LevelConfig& level() const override { return level_; }

	bool Execute(const Command& command, ScreenCallback refresh_ui) override {
		if (outcome_ != GameOutcome::kPlaying)
			return false;
		return CommandExecutor::Execute(command, world_, turn_manager_,
										std::move(refresh_ui));
	}

	bool AdvanceIfCleared() override {
		if (outcome_ != GameOutcome::kPlaying)
			return false;

		if (world_.is_player_dead() || world_.is_game_over_requested()) {
			outcome_ = GameOutcome::kLost;
			return true;
		}
		if (world_.has_alive_enemies())
			return false;

		if (!LoadNextStage()) {
			if (outcome_ == GameOutcome::kPlaying)
				outcome_ = GameOutcome::kWon;
			return true;
		}
		return true;
	}
};

#endif
