#ifndef STATUSES_IMPLEMENTATION_BURNING_STATUS_H_
#define STATUSES_IMPLEMENTATION_BURNING_STATUS_H_

#include "statuses/interfaces/status.h"
#include "statuses/interfaces/status_turn_end_ticker.h"
#include "statuses/interfaces/const_status_visitor.h"
#include "types/types.h"

class BurningStatus : public Status, public StatusTurnEndTicker {
private:
	int turns_left_;
	int damage_per_turn_;

public:
	BurningStatus(int turns, int damage_per_turn);

	void MergeWith(const Status* incoming) override;
	StatusSnapshot ToSnapshot() const override;

	void OnTurnEnd(Robot& owner) override;

	void Accept(ConstStatusVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	bool is_expired() const override { return turns_left_ <= 0; }
	StatusType type() const override { return StatusType::kBurning; }

	int turns_left() const { return turns_left_; }
	int damage_per_turn() const { return damage_per_turn_; }
};

#endif