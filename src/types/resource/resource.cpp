#include "resource.h"

#include <algorithm>

Resource::Resource(int current, int max) : max_(std::max(0, max)), current_(0) {
	current_ = Clamp(current);
}

int Resource::Clamp(int value) {
	return std::clamp(value, 0, max_);
}

bool Resource::Change(int amount) {
	if (!can_change(amount))
		return false;
	set_current(current_ + amount);
	return true;
}

bool Resource::can_change(int amount) const {
	if (amount == 0)
		return true;
	if (amount > 0)
		return current_ != max_;
	else
		return current_ >= -amount;
}

void Resource::set_current(int new_current) {
	current_ = Clamp(new_current);
}

void Resource::set_max(int new_max) {
	if (new_max < 0)
		return;
	max_ = new_max;
	set_current(current_);
}

void Resource::set_max_with_recovery(int new_max) {
	if (new_max <= max_) {
		set_max(new_max);
		return;
	}
	int dif = new_max - max_;
	max_ = new_max;
	Change(dif);
}