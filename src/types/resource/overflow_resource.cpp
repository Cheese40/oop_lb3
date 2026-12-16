#include "overflow_resource.h"

OverflowResource::OverflowResource(int current, int max) : Resource(0, max) {
	current_ = Clamp(current);
}

int OverflowResource::Clamp(int value) {
	return std::max(value, 0);
}

bool OverflowResource::can_change(int amount) const {
	if (amount >= 0)
		return true;
	return current_ >= -amount;
}