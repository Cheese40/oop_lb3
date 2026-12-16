#ifndef GAME_GAME_MODE_NAME_H_
#define GAME_GAME_MODE_NAME_H_

#include <string>

#include "game/game_mode.h"

class GameModeName {
public:
	static std::string ToName(GameMode mode);
	static GameMode FromName(const std::string& name);
};

#endif
