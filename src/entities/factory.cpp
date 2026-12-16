#include "factory.h"

#include <algorithm>
#include <cmath>

#include "abilities/abilities_config.h"
#include "robot.h"

Factory::Factory(int start_level, Coordinate pos, bool is_enemy,
				 int turn_for_spawn)
	: Entity(factory_config::kBaseHp, factory_config::kBaseHp, pos, is_enemy),
	  turns_before_spawn_(turn_for_spawn, turn_for_spawn) {
	set_level(std::clamp(start_level, 0, kMaxLevel));
	size_ = factory_config::kSize;
}

int Factory::MaxHpForLevel(int level) {
	return factory_config::kBaseHp + factory_config::kHpPerLevel * level;
}

void Factory::RecoverAfterStep() {
	turns_before_spawn_.Change(-1);
	hp_.Change(std::round(hp_.max() * factory_config::kHpRecoverPerStep));
}

bool Factory::set_level(int amount) {
	if (amount < 0 || amount > kMaxLevel)
		return false;
	level_ = amount;
	hp_.set_max_with_recovery(MaxHpForLevel(level_));
	return true;
}

FactoryAction Factory::ChooseAction() const {
	if (turns_before_spawn_.current() == 0)
		return FactoryAction::kSpawn;
	return FactoryAction::kPass;
}

std::unique_ptr<Robot> Factory::SpawnRobot(Coordinate available_pos) {
	turns_before_spawn_.Fill();
	return std::make_unique<Robot>(level_, available_pos, is_enemy_,
								   ability_sets::kNpcAbilities);
}

bool Factory::SetStat(StatType type, int new_value) {
	switch (type) {
		case StatType::kLevel:
			return set_level(new_value);
		default:
			return false;
	}
}
