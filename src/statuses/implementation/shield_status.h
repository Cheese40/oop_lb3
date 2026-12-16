#ifndef STATUSES_IMPLEMENTATION_SHIELD_STATUS_H_
#define STATUSES_IMPLEMENTATION_SHIELD_STATUS_H_

#include "statuses/interfaces/status.h"
#include "statuses/interfaces/status_damage_absorber.h"
#include "statuses/interfaces/const_status_visitor.h"
#include "types/types.h"

class ShieldStatus : public Status, public StatusDamageAbsorber {
private:
	int remaining_;
	int max_amount_ = 0;

public:
	explicit ShieldStatus(int amount, int max_amount);

	void MergeWith(const Status* incoming) override;
	StatusSnapshot ToSnapshot() const override;

	int AbsorbDamage(int damage) override;

	void RaiseTo(int amount);
	void UpdateCap(int max_hp);

	void Accept(ConstStatusVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	bool can_raise_to(int amount) const;
	bool is_expired() const override { return remaining_ <= 0; }
	StatusType type() const override { return StatusType::kShield; }

	int remaining() const { return remaining_; }
};

#endif