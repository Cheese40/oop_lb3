#ifndef ENTITIES_FACTORY_H_
#define ENTITIES_FACTORY_H_

#include <memory>

#include "entity.h"
#include "entity_visitor.h"
#include "const_entity_visitor.h"
#include "factory_config.h"
#include "types/resource/resource.h"
#include "types/types.h"

class Robot;

class Factory : public Entity {
protected:
	int level_;
	Resource turns_before_spawn_;

	bool set_level(int amount);

public:
	static constexpr int kMaxLevel = factory_config::kMaxLevel;

	Factory(int start_level, Coordinate pos, bool is_enemy,
			int turn_for_spawn = factory_config::kBaseTurnForSpawn);
	static int MaxHpForLevel(int level);

	void RecoverAfterStep();

	FactoryAction ChooseAction() const;
	std::unique_ptr<Robot> SpawnRobot(Coordinate available_pos);

	virtual bool SetStat(StatType type, int new_value) override;

	void Accept(EntityVisitor& visitor) override { visitor.Visit(*this); }
	void Accept(ConstEntityVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	int exp_reward() const override {
		return factory_config::kBaseExpReward +
			   factory_config::kExpRewardPerLevel * level_;
	}
	int turns_before_spawn() const { return turns_before_spawn_.current(); }
	int level() const { return level_; }
};

#endif
