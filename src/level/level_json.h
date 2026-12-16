#ifndef LEVEL_LEVEL_JSON_H_
#define LEVEL_LEVEL_JSON_H_

#include <string>

#include "level/level_config.h"

class LevelJson {
public:
	static std::string Serialize(const LevelConfig& level);
	static bool Deserialize(const std::string& text, LevelConfig& level,
							std::string& error);

	static std::string SerializeStage(const StageConfig& stage);
	static bool DeserializeStage(const std::string& text, StageConfig& stage,
								 std::string& error);
};

#endif