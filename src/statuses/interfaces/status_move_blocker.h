#ifndef STATUSES_INTERFACES_STATUS_MOVE_BLOCKER_H_
#define STATUSES_INTERFACES_STATUS_MOVE_BLOCKER_H_

class StatusMoveBlocker {
public:
	virtual ~StatusMoveBlocker() = default;

	virtual bool CanBlockMovement() const = 0;
	virtual bool ConsumesEnergyOnBlock() const = 0;
	virtual void OnMovementBlocked() = 0;
};

#endif