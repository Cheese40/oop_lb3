#ifndef TYPES_RESOURCE_OVERFLOW_RESOURCE_H_
#define TYPES_RESOURCE_OVERFLOW_RESOURCE_H_

#include <algorithm>

#include "resource.h"

class OverflowResource : public Resource {
protected:
	int Clamp(int value) override;

public:
	OverflowResource(int current, int max);

	void Fill() override { current_ = std::max(max_, current_); };

	bool can_change(int amount) const override;
};

#endif