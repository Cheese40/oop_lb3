#ifndef TYPES_RESOURCE_DRAINABLE_RESOURCE_H_
#define TYPES_RESOURCE_DRAINABLE_RESOURCE_H_

#include "resource.h"

class DrainableResource : public Resource {
public:
	DrainableResource(int current, int max) : Resource(current, max) {}

	bool can_change(int amount) const override;
};

#endif