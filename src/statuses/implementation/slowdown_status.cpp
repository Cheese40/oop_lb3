#include "statuses/implementation/slowdown_status.h"

#include <algorithm>

SlowdownStatus::SlowdownStatus(int turns) : turns_left_(std::max(turns, 0)) {}

void SlowdownStatus::MergeWith(const Status* incoming) {
	const auto* other = dynamic_cast<const SlowdownStatus*>(incoming);
	if (!other)
		return;
	turns_left_ += other->turns_left_;
}

StatusSnapshot SlowdownStatus::ToSnapshot() const {
	StatusSnapshot snapshot;
	snapshot.type = StatusType::kSlowdown;
	snapshot.turns_left = turns_left_;
	return snapshot;
}

void SlowdownStatus::OnTurnEnd(Robot& /*owner*/) {
	if (turns_left_ > 0)
		--turns_left_;
}