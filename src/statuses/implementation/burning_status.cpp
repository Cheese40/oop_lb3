#include "statuses/implementation/burning_status.h"

#include <algorithm>

#include "entities/robot.h"

BurningStatus::BurningStatus(int turns, int damage_per_turn)
	: turns_left_(std::max(turns, 0)),
	  damage_per_turn_(std::max(damage_per_turn, 0)) {}

void BurningStatus::MergeWith(const Status* incoming) {
	const auto* other = dynamic_cast<const BurningStatus*>(incoming);
	if (!other)
		return;
	int total_damage = damage_per_turn_ * turns_left_ +
					   other->damage_per_turn_ * other->turns_left_;
	turns_left_ += other->turns_left_;
	if (turns_left_ <= 0) {
		turns_left_ = 0;
		damage_per_turn_ = 0;
		return;
	}
	damage_per_turn_ = total_damage / turns_left_;
}

StatusSnapshot BurningStatus::ToSnapshot() const {
	StatusSnapshot snapshot;
	snapshot.type = StatusType::kBurning;
	snapshot.turns_left = turns_left_;
	snapshot.damage_per_turn = damage_per_turn_;
	return snapshot;
}

void BurningStatus::OnTurnEnd(Robot& owner) {
	if (turns_left_ <= 0)
		return;
	owner.TakeDamage(damage_per_turn_);
	--turns_left_;
}