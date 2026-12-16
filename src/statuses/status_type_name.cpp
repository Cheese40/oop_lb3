#include "status_type_name.h"

std::string StatusTypeName::ToName(StatusType type) {
	switch (type) {
		case StatusType::kSlowdown:
			return "slowdown";
		case StatusType::kOverload:
			return "overload";
		case StatusType::kBurning:
			return "burning";
		case StatusType::kShield:
			return "shield";
		case StatusType::kCount:
			return "";
	}
	return "";
}

StatusType StatusTypeName::FromName(const std::string& name) {
	if (name == "slowdown")
		return StatusType::kSlowdown;
	if (name == "overload")
		return StatusType::kOverload;
	if (name == "burning")
		return StatusType::kBurning;
	if (name == "shield")
		return StatusType::kShield;
	return StatusType::kCount;
}