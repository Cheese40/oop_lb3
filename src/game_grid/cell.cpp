#include "cell.h"

#include "entities/entity.h"
#include "game_grid_config.h"
#include "types/random.h"

void Cell::AddStatus(StatusType type) {
	if (statuses_.size() >= game_grid_config::kMaxStatusesOnCell)
		return;
	statuses_.push_back(type);
}

StatusType Cell::RemoveRandomStatus(Random& random) {
	if (statuses_.empty())
		return StatusType::kCount;
	int index = static_cast<int>(random.Index(statuses_.size()));
	StatusType type = statuses_[index];
	statuses_.erase(statuses_.begin() + index);
	return type;
}

bool Cell::has_enemy_of(const Entity& who) const {
	if (entity_ == nullptr)
		return false;
	if (entity_ == &who)
		return false;
	if (!entity_->is_alive())
		return false;
	return entity_->is_enemy() != who.is_enemy();
}