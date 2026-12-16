#ifndef LEVEL_STAGE_VALIDATOR_H_
#define LEVEL_STAGE_VALIDATOR_H_

#include <string>

class StageConfig;

class StageValidator {
public:
	static bool Validate(const StageConfig& stage, std::string& error);
};

#endif