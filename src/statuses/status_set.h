#ifndef STATUSES_STATUS_SET_H_
#define STATUSES_STATUS_SET_H_

#include <memory>
#include <vector>

#include "interfaces/status.h"

class Robot;
class StatusMoveBlocker;
class StatusAbilityBlocker;
class StatusDamageAbsorber;
class StatusTurnEndTicker;

class StatusSet {
private:
	std::vector<std::unique_ptr<Status>> all_;
	std::vector<StatusMoveBlocker*> move_blockers_;
	std::vector<StatusAbilityBlocker*> ability_blockers_;
	std::vector<StatusDamageAbsorber*> damage_absorbers_;
	std::vector<StatusTurnEndTicker*> turn_end_tickers_;

	void RemoveExpired();
	void RemoveFromIndexes(Status* status);

public:
	void Add(std::unique_ptr<Status> status);

	bool TryBlockMovement(bool& consume_energy);
	bool TryBlockAbility(bool& consume_energy);
	int AbsorbDamage(int damage);
	void OnTurnEnd(Robot& owner);

	Status* get(StatusType type);
	const Status* get(StatusType type) const;

	bool has(StatusType type) const;
	void Clear();
	const std::vector<std::unique_ptr<Status>>& all() const { return all_; }
};

#endif