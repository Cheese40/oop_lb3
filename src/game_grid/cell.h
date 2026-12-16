#ifndef GAME_GRID_CELL_H_
#define GAME_GRID_CELL_H_

#include <vector>

#include "types/types.h"

class Entity;
class Random;

class Cell {
private:
	Coordinate position_ = {};
	bool is_impassable_ = true;
	int move_cost_ = 0;
	Entity* entity_ = nullptr;
	AbilityType active_ability_ = AbilityType::kCount;
	std::vector<StatusType> statuses_;

public:
	explicit Cell(const Coordinate& position = {}, bool is_impassable = true,
				  int move_cost = 0)
		: position_(position),
		  is_impassable_(is_impassable),
		  move_cost_(move_cost) {}

	void set_entity(Entity* entity) { entity_ = entity; }
	void set_passability(bool state) { is_impassable_ = !state; }
	void set_move_cost(int cost) { move_cost_ = cost; }

	void AddStatus(StatusType type);
	StatusType RemoveRandomStatus(Random& random);
	bool has_statuses() const { return !statuses_.empty(); }
	const std::vector<StatusType>& statuses() const { return statuses_; }

	void set_active_ability(AbilityType type) { active_ability_ = type; }
	void clear_active_ability() { active_ability_ = AbilityType::kCount; }
	AbilityType active_ability() const { return active_ability_; }

	bool has_enemy_of(const Entity& who) const;

	Coordinate position() const { return position_; }
	int move_cost() const { return move_cost_; }
	Entity* entity() const { return entity_; }
	bool is_impassable() const { return is_impassable_; }
	bool is_available() const { return entity_ == nullptr && !is_impassable_; }
};

#endif