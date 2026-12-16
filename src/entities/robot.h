#ifndef ENTITIES_ROBOT_H_
#define ENTITIES_ROBOT_H_

#include <vector>

#include "abilities/ability_set.h"
#include "const_entity_visitor.h"
#include "entity.h"
#include "entity_visitor.h"
#include "robot_config.h"
#include "statuses/status_set.h"
#include "types/resource/overflow_resource.h"
#include "types/resource/resource.h"
#include "types/types.h"

class Cell;
class GameGrid;
class Random;

class Robot : public Entity {
protected:
	int attack_power_;
	Resource energy_;
	OverflowResource exp_;
	Resource move_points_;
	int level_ = 0;
	int view_range_;

	StatusSet statuses_;
	AbilitySet abilities_;

	ActionResult Interaction(Entity& other_entity);

	bool set_level(int amount);
	bool GainExp(int amount);
	void GainRewardsFor(const std::vector<Entity*>& killed);

public:
	static constexpr int kMaxLevel = robot_config::kMaxLevel;

	Robot(int start_level, Coordinate pos, bool is_enemy,
		  std::vector<AbilityType> allowed);
	static int MaxHpForLevel(int level);
	static int MaxExpForLevel(int level);

	virtual ActionResult Move(int dx, int dy, const Cell& target);
	void RecoverAfterStep();
	void PrepareForLevel();
	void RestoreStats(int hp, int energy, int exp, int move_points);
	RobotAction ChooseAction(const std::vector<Entity*>& entities,
							 Random& random) const;

	virtual bool SetStat(StatType type, int new_value) override;
	virtual bool ChangeStat(StatType type, int amount) override;

	int TakeDamage(int amount) override;

	void Accept(EntityVisitor& visitor) override { visitor.Visit(*this); }
	void Accept(ConstEntityVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	ActionResult UseAbility(AbilityType type, Coordinate target, GameGrid& grid,
							ScreenCallback refresh_ui);

	bool can_use_ability(AbilityType type) const;
	bool can_use_ability(AbilityType type, const Cell& target) const;
	AbilitySet& abilities() { return abilities_; }
	const AbilitySet& abilities() const { return abilities_; }
	StatusSet& statuses() { return statuses_; }
	const StatusSet& statuses() const { return statuses_; }
	std::vector<AbilityType> available_to_use() const;

	virtual bool can_see(Coordinate pos) const;

	int attack_power() const { return attack_power_; }
	int energy() const { return energy_.current(); }
	int max_energy() const { return energy_.max(); }
	int exp() const { return exp_.current(); }
	int exp_for_upgrade() const { return exp_.max(); }
	int exp_reward() const override;
	int move_points() const { return move_points_.current(); }
	int max_move_points() const { return move_points_.max(); }
	int level() const { return level_; }
};

#endif
