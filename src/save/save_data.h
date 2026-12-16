#ifndef SAVE_SAVE_DATA_H_
#define SAVE_SAVE_DATA_H_

#include <string>

#include "game/game_snapshot.h"
#include "save/save_config.h"

struct SaveData {
	int version = save_config::kVersion;
	std::string name;
	std::string saved_at;
	GameSnapshot game;
};

#endif
