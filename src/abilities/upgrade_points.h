#ifndef ABILITIES_UPGRADE_POINTS_H_
#define ABILITIES_UPGRADE_POINTS_H_

class UpgradePoints {
private:
	int value_ = 0;

public:
	UpgradePoints() = default;
	explicit UpgradePoints(int initial) : value_(initial) {}

	void Change(int amount) { value_ += amount; }
	bool Spend(int amount) {
		if (!can_spend(amount))
			return false;
		value_ -= amount;
		return true;
	}

	bool can_spend(int amount) const { return value_ >= amount; }
	int value() const { return value_; }
};

#endif