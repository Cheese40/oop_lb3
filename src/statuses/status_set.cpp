#include "status_set.h"

#include <algorithm>

#include "interfaces/status_move_blocker.h"
#include "interfaces/status_ability_blocker.h"
#include "interfaces/status_damage_absorber.h"
#include "interfaces/status_turn_end_ticker.h"

const Status* StatusSet::get(StatusType type) const {
	for (const auto& status : all_)
		if (status->type() == type)
			return status.get();
	return nullptr;
}

Status* StatusSet::get(StatusType type) {
	return const_cast<Status*>(static_cast<const StatusSet*>(this)->get(type));
}

void StatusSet::RemoveExpired() {
	for (const auto& status : all_)
		if (status->is_expired())
			RemoveFromIndexes(status.get());

	all_.erase(std::remove_if(all_.begin(), all_.end(),
							  [](const std::unique_ptr<Status>& status) {
								  return status->is_expired();
							  }),
			   all_.end());
}

void StatusSet::RemoveFromIndexes(Status* status) {
	if (!status)
		return;

	auto remove_one = [](auto& vec, auto* target_interface) {
		if (!target_interface)
			return;
		auto it = std::find(vec.begin(), vec.end(), target_interface);
		if (it != vec.end())
			vec.erase(it);
	};
	remove_one(move_blockers_, dynamic_cast<StatusMoveBlocker*>(status));
	remove_one(ability_blockers_, dynamic_cast<StatusAbilityBlocker*>(status));
	remove_one(damage_absorbers_, dynamic_cast<StatusDamageAbsorber*>(status));
	remove_one(turn_end_tickers_, dynamic_cast<StatusTurnEndTicker*>(status));
}

void StatusSet::Add(std::unique_ptr<Status> status) {
	if (Status* existing = get(status->type())) {
		existing->MergeWith(status.get());
		return;
	}

	if (auto* s = dynamic_cast<StatusMoveBlocker*>(status.get()))
		move_blockers_.push_back(s);

	if (auto* s = dynamic_cast<StatusAbilityBlocker*>(status.get()))
		ability_blockers_.push_back(s);

	if (auto* s = dynamic_cast<StatusDamageAbsorber*>(status.get()))
		damage_absorbers_.push_back(s);

	if (auto* s = dynamic_cast<StatusTurnEndTicker*>(status.get()))
		turn_end_tickers_.push_back(s);

	all_.push_back(std::move(status));
}

bool StatusSet::TryBlockMovement(bool& consume_energy) {
	consume_energy = false;
	StatusMoveBlocker* paid_blocker = nullptr;

	for (auto* blocker : move_blockers_) {
		if (!blocker->CanBlockMovement())
			continue;
		if (!blocker->ConsumesEnergyOnBlock()) {
			blocker->OnMovementBlocked();
			RemoveExpired();
			return true;
		}
		if (paid_blocker == nullptr)
			paid_blocker = blocker;
	}

	if (paid_blocker != nullptr) {
		paid_blocker->OnMovementBlocked();
		consume_energy = true;
		RemoveExpired();
		return true;
	}

	return false;
}

bool StatusSet::TryBlockAbility(bool& consume_energy) {
	consume_energy = false;
	StatusAbilityBlocker* paid_blocker = nullptr;

	for (auto* blocker : ability_blockers_) {
		if (!blocker->CanBlockAbility())
			continue;
		if (!blocker->ConsumesEnergyOnBlock()) {
			blocker->OnAbilityBlocked();
			RemoveExpired();
			return true;
		}
		if (paid_blocker == nullptr)
			paid_blocker = blocker;
	}

	if (paid_blocker != nullptr) {
		paid_blocker->OnAbilityBlocked();
		RemoveExpired();
		consume_energy = true;
		return true;
	}

	return false;
}

int StatusSet::AbsorbDamage(int damage) {
	for (auto* absorber : damage_absorbers_)
		damage = absorber->AbsorbDamage(damage);
	RemoveExpired();
	return damage;
}

void StatusSet::OnTurnEnd(Robot& owner) {
	for (auto* ticker : turn_end_tickers_)
		ticker->OnTurnEnd(owner);
	RemoveExpired();
}

bool StatusSet::has(StatusType type) const {
	return get(type) != nullptr;
}

void StatusSet::Clear() {
	all_.clear();
	move_blockers_.clear();
	ability_blockers_.clear();
	damage_absorbers_.clear();
	turn_end_tickers_.clear();
}