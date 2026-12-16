#include "game/game_mode_name.h"

std::string GameModeName::ToName(GameMode mode) {
	switch (mode) {
		case GameMode::kFixed:
			return "fixed";
		case GameMode::kRandom:
			return "random";
		case GameMode::kEndless:
			return "endless";
		case GameMode::kCount:
			return "";
	}
	return "";
}

GameMode GameModeName::FromName(const std::string& name) {
	if (name == "fixed")
		return GameMode::kFixed;
	if (name == "random")
		return GameMode::kRandom;
	if (name == "endless")
		return GameMode::kEndless;
	return GameMode::kCount;
}
