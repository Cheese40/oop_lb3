#include "statuses/implementation/overload_status.h"

OverloadStatus::OverloadStatus(bool active) : active_(active) {}

StatusSnapshot OverloadStatus::ToSnapshot() const {
	StatusSnapshot snapshot;
	snapshot.type = StatusType::kOverload;
	snapshot.active = active_;
	return snapshot;
}
