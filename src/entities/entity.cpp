#include "entity.h"

#include <algorithm>

int Entity::TakeDamage(int amount) {
	if (amount <= 0 || !is_alive_)
		return 0;
	int before = hp_.current();
	hp_.set_current(before - amount);
	if (hp_.current() <= 0)
		is_alive_ = false;
	return before - hp_.current();
}

int Entity::Heal(int amount) {
	if (amount <= 0 || !is_alive_)
		return 0;
	int room = hp_.max() - hp_.current();
	int healed = std::min(amount, room);
	hp_.set_current(hp_.current() + healed);
	return healed;
}

void Entity::InstantKill() {
	hp_.set_current(0);
	is_alive_ = false;
}