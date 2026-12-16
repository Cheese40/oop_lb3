#ifndef STATUSES_IMPLEMENTATION_OVERLOAD_STATUS_H_
#define STATUSES_IMPLEMENTATION_OVERLOAD_STATUS_H_

#include "statuses/interfaces/status.h"
#include "statuses/interfaces/status_ability_blocker.h"
#include "statuses/interfaces/const_status_visitor.h"
#include "types/types.h"

class OverloadStatus : public Status, public StatusAbilityBlocker {
private:
	bool active_ = true;

public:
	explicit OverloadStatus(bool active = true);

	void MergeWith(const Status* /*incoming*/) override {}
	StatusSnapshot ToSnapshot() const override;

	bool CanBlockAbility() const override { return active_; }
	bool ConsumesEnergyOnBlock() const override { return true; }
	void OnAbilityBlocked() override { active_ = false; }

	void Accept(ConstStatusVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	bool is_expired() const override { return !active_; }
	StatusType type() const override { return StatusType::kOverload; }

	bool active() const { return active_; }
};

#endif