#ifndef STATUSES_INTERFACES_STATUS_ABILITY_BLOCKER_H_
#define STATUSES_INTERFACES_STATUS_ABILITY_BLOCKER_H_

class StatusAbilityBlocker {
public:
	virtual ~StatusAbilityBlocker() = default;

	virtual bool CanBlockAbility() const = 0;
	virtual bool ConsumesEnergyOnBlock() const = 0;
	virtual void OnAbilityBlocked() = 0;
};

#endif