#include "drainable_resource.h"

bool DrainableResource::can_change(int amount) const {
	if (amount == 0)
		return true;

	if (amount > 0)
		return current_ != max_;

	return current_ != 0;
}