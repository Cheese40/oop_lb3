#ifndef GAME_IGAME_H_
#define GAME_IGAME_H_

#include <cstdint>
#include <string>

#include "game/game_mode.h"
#include "game/game_outcome.h"
#include "level/level_config.h"
#include "types/types.h"

class World;
class Command;

class IGame {
public:
	virtual ~IGame() = default;

	virtual World& world() = 0;
	virtual const World& world() const = 0;
	virtual bool has_stage() const = 0;
	virtual int stage_index() const = 0;
	virtual int stage_count() const = 0;
	virtual GameOutcome outcome() const = 0;
	virtual std::uint32_t game_seed() const = 0;
	virtual GameMode mode() const = 0;
	virtual std::string random_state() const = 0;
	virtual const LevelConfig& level() const = 0;

	virtual bool Execute(const Command& command, ScreenCallback refresh_ui) = 0;
	virtual bool AdvanceIfCleared() = 0;
};

#endif
