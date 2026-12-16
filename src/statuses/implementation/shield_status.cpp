#include "statuses/implementation/shield_status.h"

#include <algorithm>
#include <cmath>

#include "statuses/status_config.h"

ShieldStatus::ShieldStatus(int amount, int max_hp)
	: remaining_(std::max(amount, 0)) {
	UpdateCap(max_hp);
	remaining_ = std::clamp(remaining_, 0, max_amount_);
}

void ShieldStatus::MergeWith(const Status* incoming) {
	const auto* other = dynamic_cast<const ShieldStatus*>(incoming);
	if (!other)
		return;
	remaining_ = std::clamp(remaining_ + other->remaining_, 0, max_amount_);
}

StatusSnapshot ShieldStatus::ToSnapshot() const {
	StatusSnapshot snapshot;
	snapshot.type = StatusType::kShield;
	snapshot.remaining = remaining_;
	return snapshot;
}

int ShieldStatus::AbsorbDamage(int damage) {
	if (damage <= 0)
		return damage;
	int absorbed = std::min(damage, remaining_);
	remaining_ -= absorbed;
	return damage - absorbed;
}

void ShieldStatus::RaiseTo(int amount) {
	remaining_ = std::max(remaining_, amount);
	remaining_ = std::min(remaining_, max_amount_);
}

bool ShieldStatus::can_raise_to(int amount) const {
	int target = std::min(amount, max_amount_);
	return remaining_ < target;
}

void ShieldStatus::UpdateCap(int max_hp) {
	if (max_hp < 0) {
		max_amount_ = 0;
		return;
	}
	max_amount_ = std::round(max_hp * shield_config::kMaxShieldPercent);
	remaining_ = std::min(remaining_, max_amount_);
}
