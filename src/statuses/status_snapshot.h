#ifndef STATUSES_STATUS_SNAPSHOT_H_
#define STATUSES_STATUS_SNAPSHOT_H_

#include "types/types.h"

struct StatusSnapshot {
	StatusType type = StatusType::kCount;
	int turns_left = 0;
	int damage_per_turn = 0;
	int remaining = 0;
	bool active = true;
};

#endif
