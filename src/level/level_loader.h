#ifndef LEVEL_LEVEL_LOADER_H_
#define LEVEL_LEVEL_LOADER_H_

#include <string>
#include <vector>

#include "level/level_config.h"

struct LevelFileResult {
	bool success = true;
	std::string error;
	LevelConfig level;
};

class LevelLoader {
public:
	static LevelFileResult LoadFile(const std::string& path);
	static std::vector<std::string> ListFiles(const std::string& directory);
};

#endif
