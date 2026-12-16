#ifndef SAVE_SAVE_SERIALIZER_H_
#define SAVE_SAVE_SERIALIZER_H_

#include <string>

#include "save/save_data.h"

class IGame;

class SaveSerializer {
public:
	static SaveData Capture(const IGame& game, const std::string& name,
							const std::string& saved_at);
	static std::string Serialize(const SaveData& data);
	static bool Deserialize(const std::string& text, SaveData& data,
							std::string& error);
};

#endif
