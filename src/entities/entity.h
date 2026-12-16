#ifndef ENTITIES_ENTITY_H_
#define ENTITIES_ENTITY_H_

#include "types/resource/drainable_resource.h"
#include "types/types.h"
#include "entity_visitor.h"
#include "const_entity_visitor.h"

class Entity {
protected:
	DrainableResource hp_;
	Coordinate position_;
	bool is_enemy_;
	bool is_alive_ = true;
	int size_ = 1;

	void ChangePosition(int delta_x, int delta_y) {
		position_ = position_.Shifted(delta_x, delta_y);
	}

	Entity(int hp, int max_hp, Coordinate pos, bool is_enemy)
		: hp_(hp, max_hp), position_(pos), is_enemy_(is_enemy) {}

public:
	virtual ~Entity() = default;

	virtual int TakeDamage(int amount);
	int Heal(int amount);

	virtual void Accept(EntityVisitor& visitor) = 0;
	virtual void Accept(ConstEntityVisitor& visitor) const = 0;

	virtual bool ChangeStat(StatType /*type*/, int /*amount*/) { return false; }
	virtual bool SetStat(StatType /*type*/, int /*new_value*/) { return false; }

	void InstantKill();

	virtual void SetPosition(Coordinate pos) { position_ = pos; }

	virtual int exp_reward() const { return 0; }
	int size() const { return size_; }
	Coordinate position() const { return position_; }
	int hp() const { return hp_.current(); }
	int max_hp() const { return hp_.max(); }
	bool is_alive() const { return is_alive_; }
	bool is_enemy() const { return is_enemy_; }
};

#endif