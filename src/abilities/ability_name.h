#ifndef ABILITIES_ABILITY_NAME_H_
#define ABILITIES_ABILITY_NAME_H_

#include <string>

#include "types/types.h"

class AbilityName {
private:
	AbilityName() = delete;

public:
	static std::string Of(AbilityType type);
	static AbilityType FromString(const std::string& name);
};

#endif