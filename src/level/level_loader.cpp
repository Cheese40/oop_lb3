#include "level_loader.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "level/level_json.h"
#include "level/level_loader_config.h"

namespace {
bool HasLevelExtension(const std::filesystem::path& path) {
	return path.extension() == level_loader_config::kLevelExtension;
}
}  // namespace

LevelFileResult LevelLoader::LoadFile(const std::string& path) {
	std::ifstream stream(path);
	if (!stream)
		return {false, path + ": cannot open file", {}};

	std::ostringstream buffer;
	buffer << stream.rdbuf();

	LevelFileResult result;
	if (!LevelJson::Deserialize(buffer.str(), result.level, result.error))
		return {false, path + ": " + result.error, {}};

	result.success = true;
	return result;
}

std::vector<std::string> LevelLoader::ListFiles(const std::string& directory) {
	std::vector<std::string> files;

	std::error_code error;
	std::filesystem::directory_iterator iterator(directory, error);
	if (error)
		return files;

	for (const std::filesystem::directory_entry& entry : iterator) {
		if (!entry.is_regular_file())
			continue;
		if (!HasLevelExtension(entry.path()))
			continue;
		files.push_back(entry.path().string());
	}

	std::sort(files.begin(), files.end());
	return files;
}
