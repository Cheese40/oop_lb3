#ifndef STATUSES_IMPLEMENTATION_SLOWDOWN_STATUS_H_
#define STATUSES_IMPLEMENTATION_SLOWDOWN_STATUS_H_

#include "statuses/interfaces/status.h"
#include "statuses/interfaces/status_move_blocker.h"
#include "statuses/interfaces/status_turn_end_ticker.h"
#include "statuses/interfaces/const_status_visitor.h"
#include "types/types.h"

class SlowdownStatus : public Status,
					   public StatusMoveBlocker,
					   public StatusTurnEndTicker {
private:
	int turns_left_;

public:
	explicit SlowdownStatus(int turns = 1);

	void MergeWith(const Status* incoming) override;
	StatusSnapshot ToSnapshot() const override;

	bool CanBlockMovement() const override { return turns_left_ > 0; }
	bool ConsumesEnergyOnBlock() const override { return false; }
	void OnMovementBlocked() override {}

	void OnTurnEnd(Robot& /*owner*/) override;

	void Accept(ConstStatusVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	bool is_expired() const override { return turns_left_ <= 0; }
	StatusType type() const override { return StatusType::kSlowdown; }

	int turns_left() const { return turns_left_; }
};

#endif