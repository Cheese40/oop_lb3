#ifndef STATUSES_STATUS_FACTORY_H_
#define STATUSES_STATUS_FACTORY_H_

#include <memory>

#include "statuses/interfaces/status.h"
#include "statuses/status_snapshot.h"
#include "types/types.h"

class StatusFactory {
public:
	static std::unique_ptr<Status> Create(StatusType type, int level,
										  int max_hp);
	static std::unique_ptr<Status> FromSnapshot(const StatusSnapshot& snapshot,
												int max_hp);
};

#endif