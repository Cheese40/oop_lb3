#include "status_name.h"

#include "statuses/status_type_name.h"

std::string StatusName::Name(StatusType type) {
	return StatusTypeName::ToName(type);
}

std::string StatusName::Emoji(StatusType type) {
	switch (type) {
		case StatusType::kSlowdown:
			return "💤";
		case StatusType::kOverload:
			return "⚡";
		case StatusType::kBurning:
			return "🔥";
		case StatusType::kShield:
			return "⛉ ";
		case StatusType::kCount:
			return "";
	}
	return "";
}

bool StatusName::IsNegative(StatusType type) {
	switch (type) {
		case StatusType::kSlowdown:
		case StatusType::kOverload:
		case StatusType::kBurning:
			return true;
		default:
			return false;
	}
}