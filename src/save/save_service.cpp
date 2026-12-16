#include "save/save_service.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

#include "game/game_factory.h"
#include "save/save_data.h"
#include "save/save_serializer.h"
#include "save/save_validator.h"

namespace {
bool HasSaveExtension(const std::filesystem::path& path) {
	return path.extension() == save_config::kSaveExtension;
}

bool ReadFile(const std::string& path, std::string& text, std::string& error) {
	std::ifstream stream(path, std::ios::binary);
	if (!stream) {
		error = path + ": cannot open file";
		return false;
	}

	std::ostringstream buffer;
	buffer << stream.rdbuf();
	if (stream.bad()) {
		error = path + ": cannot read file";
		return false;
	}
	text = buffer.str();
	return true;
}

std::string FormatTime(const std::tm& time, const char* format) {
	std::ostringstream stream;
	stream << std::put_time(&time, format);
	return stream.str();
}

std::filesystem::path UniquePath(const std::filesystem::path& directory,
								 const std::string& base) {
	std::filesystem::path path =
		directory / (base + save_config::kSaveExtension);
	if (!std::filesystem::exists(path))
		return path;

	for (int i = 1;; ++i) {
		path = directory /
			   (base + "_" + std::to_string(i) + save_config::kSaveExtension);
		if (!std::filesystem::exists(path))
			return path;
	}
}
}  // namespace

SaveFileResult SaveService::Save(const IGame& game, const std::string& name,
								 const std::string& directory) {
	SaveFileResult result;

	if (!game.has_stage()) {
		result.success = false;
		result.error = "game has no active stage";
		return result;
	}
	if (game.outcome() != GameOutcome::kPlaying) {
		result.success = false;
		result.error = "game is already over";
		return result;
	}

	std::time_t now = std::time(nullptr);
	std::tm* local_time = std::localtime(&now);
	if (local_time == nullptr) {
		result.success = false;
		result.error = "cannot get current time";
		return result;
	}

	const std::string saved_at = FormatTime(*local_time, "%Y-%m-%d %H:%M:%S");
	const std::string file_base = FormatTime(*local_time, "%Y-%m-%d_%H-%M-%S");

	SaveData data = SaveSerializer::Capture(game, name, saved_at);
	std::string validation_error;
	if (!SaveValidator::Validate(data, validation_error)) {
		result.success = false;
		result.error = "cannot save invalid game state: " + validation_error;
		return result;
	}

	const std::string text = SaveSerializer::Serialize(data);

	std::error_code error;
	std::filesystem::create_directories(directory, error);
	if (error) {
		result.success = false;
		result.error = directory + ": " + error.message();
		return result;
	}

	const std::filesystem::path path = UniquePath(directory, file_base);
	const std::filesystem::path temp_path = path.string() + ".tmp";

	std::ofstream stream(temp_path, std::ios::binary | std::ios::trunc);
	if (!stream) {
		result.success = false;
		result.error = temp_path.string() + ": cannot open file";
		return result;
	}

	stream.write(text.data(), static_cast<std::streamsize>(text.size()));
	stream.flush();
	if (!stream) {
		stream.close();
		std::filesystem::remove(temp_path, error);
		result.success = false;
		result.error = temp_path.string() + ": cannot write file";
		return result;
	}
	stream.close();
	if (!stream) {
		std::filesystem::remove(temp_path, error);
		result.success = false;
		result.error = temp_path.string() + ": cannot close file";
		return result;
	}

	std::error_code rename_error;
	std::filesystem::rename(temp_path, path, rename_error);
	if (rename_error) {
		std::filesystem::remove(temp_path, error);
		result.success = false;
		result.error = path.string() + ": " + rename_error.message();
		return result;
	}

	result.path = path.string();
	return result;
}

SaveLoadResult SaveService::Load(const std::string& path) {
	SaveLoadResult result;

	std::string text;
	std::string read_error;
	if (!ReadFile(path, text, read_error)) {
		result.success = false;
		result.error = read_error;
		return result;
	}

	SaveData data;
	std::string error;
	if (!SaveSerializer::Deserialize(text, data, error)) {
		result.success = false;
		result.error = path + ": " + error;
		return result;
	}
	if (!SaveValidator::Validate(data, error)) {
		result.success = false;
		result.error = path + ": " + error;
		return result;
	}

	std::unique_ptr<IGame> game = GameFactory::Restore(data.game);
	if (!game) {
		result.success = false;
		result.error = path + ": cannot restore game";
		return result;
	}
	result.game = std::move(game);
	return result;
}

std::vector<SaveInfo> SaveService::List(const std::string& directory) {
	std::vector<SaveInfo> result;

	std::error_code error;
	std::filesystem::directory_iterator iterator(directory, error);
	if (error)
		return result;

	for (const std::filesystem::directory_entry& entry : iterator) {
		if (!entry.is_regular_file())
			continue;
		if (!HasSaveExtension(entry.path()))
			continue;

		SaveInfo info;
		info.path = entry.path().string();

		std::string text;
		std::string read_error;
		if (!ReadFile(info.path, text, read_error)) {
			info.valid = false;
			info.error = read_error;
			info.name = entry.path().stem().string();
			result.push_back(std::move(info));
			continue;
		}

		SaveData data;
		std::string parse_error;
		if (!SaveSerializer::Deserialize(text, data, parse_error) ||
			!SaveValidator::Validate(data, parse_error)) {
			info.valid = false;
			info.error = info.path + ": " + parse_error;
			info.name = entry.path().stem().string();
			result.push_back(std::move(info));
			continue;
		}

		info.name =
			data.name.empty() ? entry.path().stem().string() : data.name;
		info.saved_at = data.saved_at;
		result.push_back(std::move(info));
	}

	std::sort(result.begin(), result.end(),
			  [](const SaveInfo& left, const SaveInfo& right) {
				  if (left.valid != right.valid)
					  return left.valid;
				  if (left.saved_at != right.saved_at)
					  return left.saved_at > right.saved_at;
				  return left.path > right.path;
			  });
	return result;
}
