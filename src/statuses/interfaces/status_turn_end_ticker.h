#ifndef STATUSES_INTERFACES_STATUS_TURN_END_TICKER_H_
#define STATUSES_INTERFACES_STATUS_TURN_END_TICKER_H_

class Robot;

class StatusTurnEndTicker {
public:
	virtual ~StatusTurnEndTicker() = default;

	virtual void OnTurnEnd(Robot& owner) = 0;
};

#endif