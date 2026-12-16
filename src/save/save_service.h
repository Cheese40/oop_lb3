#ifndef SAVE_SAVE_SERVICE_H_
#define SAVE_SAVE_SERVICE_H_

#include <memory>
#include <string>
#include <vector>

#include "game/igame.h"
#include "save/save_config.h"

struct SaveInfo {
	std::string path;
	std::string name;
	std::string saved_at;
	bool valid = true;
	std::string error;
};

struct SaveFileResult {
	bool success = true;
	std::string error;
	std::string path;
};

struct SaveLoadResult {
	bool success = true;
	std::string error;
	std::unique_ptr<IGame> game;
};

class SaveService {
public:
	static SaveFileResult Save(
		const IGame& game, const std::string& name,
		const std::string& directory = save_config::kSavesDirectory);
	static SaveLoadResult Load(const std::string& path);
	static std::vector<SaveInfo> List(
		const std::string& directory = save_config::kSavesDirectory);
};

#endif
