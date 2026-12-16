#ifndef SAVE_SAVE_VALIDATOR_H_
#define SAVE_SAVE_VALIDATOR_H_

#include <string>

struct SaveData;

class SaveValidator {
public:
	static bool Validate(const SaveData& data, std::string& error);
};

#endif
