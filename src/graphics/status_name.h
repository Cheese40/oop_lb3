#ifndef GRAPHICS_STATUS_NAME_H_
#define GRAPHICS_STATUS_NAME_H_

#include <string>

#include "types/types.h"

class StatusName {
private:
	StatusName() = delete;

public:
	static std::string Name(StatusType type);
	static std::string Emoji(StatusType type);
	static bool IsNegative(StatusType type);
};

#endif