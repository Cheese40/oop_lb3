#ifndef STATUSES_STATUS_TYPE_NAME_H_
#define STATUSES_STATUS_TYPE_NAME_H_

#include <string>

#include "types/types.h"

class StatusTypeName {
public:
	static std::string ToName(StatusType type);
	static StatusType FromName(const std::string& name);
};

#endif