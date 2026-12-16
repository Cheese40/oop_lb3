#ifndef STATUSES_INTERFACES_STATUS_DAMAGE_ABSORBER_H_
#define STATUSES_INTERFACES_STATUS_DAMAGE_ABSORBER_H_

class StatusDamageAbsorber {
public:
	virtual ~StatusDamageAbsorber() = default;

	virtual int AbsorbDamage(int damage) = 0;
};

#endif