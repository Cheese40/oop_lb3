#include "robot.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

#include "types/random.h"
#include "game_grid/game_grid.h"
#include "game_grid/cell.h"
#include "types/resource/drainable_resource.h"
#include "statuses/implementation/shield_status.h"

namespace {
int TotalPointsUpTo(int level) {
	int total = 0;
	for (int n = 1; n <= level; ++n)
		total += n;
	return total;
}
}  // namespace

Robot::Robot(int start_level, Coordinate pos, bool is_enemy,
			 std::vector<AbilityType> allowed)
	: Entity(robot_config::kBaseHp, robot_config::kBaseHp, pos, is_enemy),
	  attack_power_(robot_config::kBaseAttack),
	  energy_(robot_config::kBaseEnergy, robot_config::kBaseEnergy),
	  exp_(0, 0),
	  move_points_(robot_config::kBaseMovePoints,
				   robot_config::kBaseMovePoints),
	  view_range_(robot_config::kBaseViewRange),
	  abilities_(std::move(allowed)) {
	set_level(std::clamp(start_level, 0, kMaxLevel));
}

int Robot::MaxHpForLevel(int level) {
	return robot_config::kBaseHp + robot_config::kHpPerLevel * level;
}

int Robot::MaxExpForLevel(int level) {
	return robot_config::kBaseExp +
		   robot_config::kExpPerLevel *
			   static_cast<int>(std::round(
				   std::pow(level, robot_config::kExpPerLevelPower)));
}

bool Robot::GainExp(int amount) {
	if (amount < 0 || exp_.max() <= 0)
		return false;
	exp_.Change(amount);
	while (exp_.Change(-exp_.max())) {
		if (level_ == kMaxLevel) {
			exp_.set_current(exp_.max() - 1);
			break;
		}
		set_level(level_ + 1);
	}
	return true;
}

void Robot::GainRewardsFor(const std::vector<Entity*>& killed) {
	for (Entity* entity : killed)
		GainExp(entity->exp_reward());
}

bool Robot::set_level(int amount) {
	if (amount < 0 || amount > kMaxLevel)
		return false;
	if (amount < level_)
		exp_.set_current(0);

	abilities_.change_points(TotalPointsUpTo(amount) - TotalPointsUpTo(level_));

	level_ = amount;
	hp_.set_max_with_recovery(MaxHpForLevel(level_));
	exp_.set_max(MaxExpForLevel(level_));
	attack_power_ =
		robot_config::kBaseAttack + robot_config::kAttackPerLevel * level_;

	Status* shield_status = statuses_.get(StatusType::kShield);
	if (auto* shield = dynamic_cast<ShieldStatus*>(shield_status))
		shield->UpdateCap(hp_.max());

	return true;
}

ActionResult Robot::Interaction(Entity& other_entity) {
	if (!energy_.can_change(-robot_config::kEnergyForInteraction))
		return {false};

	if (other_entity.is_enemy() == is_enemy_) {
		int healed = other_entity.Heal(
			std::round(attack_power_ * robot_config::kHealPercent));
		if (healed == 0)
			return {false};
	} else {
		int damage = other_entity.TakeDamage(attack_power_);
		if (damage == 0)
			return {false};
	}

	energy_.Change(-robot_config::kEnergyForInteraction);
	if (!other_entity.is_alive()) {
		ActionResult result{true, {&other_entity}};
		GainRewardsFor(result.killed_entities);
		return result;
	}
	return {true};
}

ActionResult Robot::Move(int dx, int dy, const Cell& target) {
	if (std::abs(dx) + std::abs(dy) != 1)
		return {false};
	if (target.entity() != nullptr)
		return Interaction(*target.entity());
	if (target.is_impassable())
		return {false};

	if (!move_points_.can_change(-target.move_cost()))
		return {false};
	if (!energy_.can_change(-robot_config::kEnergyForMove))
		return {false};

	bool consume_energy = false;
	if (statuses_.TryBlockMovement(consume_energy)) {
		if (consume_energy)
			energy_.Change(-robot_config::kEnergyForMove);
		return {false};
	}

	move_points_.Change(-target.move_cost());
	energy_.Change(-robot_config::kEnergyForMove);
	ChangePosition(dx, dy);
	return {true};
}

void Robot::RecoverAfterStep() {
	hp_.Change(std::round(hp_.max() * robot_config::kHpRecoverPerStep));
	energy_.Fill();
	move_points_.Fill();
	statuses_.OnTurnEnd(*this);
}

void Robot::RestoreStats(int hp, int energy, int exp, int move_points) {
	hp_.set_current(hp);
	energy_.set_current(energy);
	exp_.set_current(exp);
	move_points_.set_current(move_points);
	is_alive_ = hp_.current() > 0;
}

void Robot::PrepareForLevel() {
	energy_.Fill();
	move_points_.Fill();
	statuses_.Clear();
}

RobotAction Robot::ChooseAction(const std::vector<Entity*>& entities,
								Random& random) const {
	int ability_use_chance =
		static_cast<int>(robot_config::kAbilityUseChance * 100);
	if (hp() < max_hp() * robot_config::kAbilityUseHpPercent &&
		random.Chance(ability_use_chance)) {
		for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i)
			if (can_use_ability(static_cast<AbilityType>(i)))
				return {RobotActionType::kUseAbility, {}};
	}

	if (!abilities_.available_to_learn().empty())
		return {RobotActionType::kLearnAbility, {}};

	if (!abilities_.available_to_upgrade().empty())
		return {RobotActionType::kUpgradeAbility, {}};

	Coordinate cur_pos = position();
	const Entity* target = nullptr;
	int min_target_distance = view_range_ + 1;
	for (const Entity* entity : entities) {
		if (entity == this)
			continue;
		if (!entity->is_alive())
			continue;
		if (!can_see(entity->position()))
			continue;
		if (entity->is_enemy() == is_enemy_)
			if (entity->hp() >
				(entity->max_hp()) * robot_config::kHpPercentForHelpAlly)
				continue;

		int distance = entity->position().DistanceTo(cur_pos);
		if (distance < min_target_distance) {
			min_target_distance = distance;
			target = entity;
		}
	}
	if (target != nullptr)
		return {RobotActionType::kMoveToPosition, target->position()};

	if (energy() < max_energy())
		return {RobotActionType::kPass, {}};

	return {RobotActionType::kRandomMove, {}};
}

std::vector<AbilityType> Robot::available_to_use() const {
	std::vector<AbilityType> result;
	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		auto type = static_cast<AbilityType>(i);
		if (can_use_ability(type))
			result.push_back(type);
	}
	return result;
}

bool Robot::can_see(Coordinate pos) const {
	return position_.DistanceTo(pos) <= view_range_;
}

int Robot::exp_reward() const {
	return robot_config::kBaseExpReward +
		   robot_config::kExpRewardPerLevel *
			   std::round(std::pow(level_, robot_config::kExpPerLevelPower));
}

bool Robot::SetStat(StatType type, int new_value) {
	switch (type) {
		case StatType::kLevel:
			return set_level(new_value);
		default:
			return false;
	}
}

bool Robot::ChangeStat(StatType type, int amount) {
	switch (type) {
		case StatType::kMovePoints:
			return move_points_.Change(amount);
		case StatType::kEnergy:
			return energy_.Change(amount);
		case StatType::kExp:
			return GainExp(amount);
		default:
			return Entity::ChangeStat(type, amount);
	}
}

int Robot::TakeDamage(int amount) {
	if (amount <= 0)
		return 0;
	int damage = statuses_.AbsorbDamage(amount);
	int absorbed = amount - damage;
	return absorbed + Entity::TakeDamage(damage);
}

ActionResult Robot::UseAbility(AbilityType type, Coordinate target,
							   GameGrid& grid, ScreenCallback refresh_ui) {
	const Cell& target_cell = grid.cell(target);
	if (!can_use_ability(type, target_cell))
		return {false};

	const Ability* ability = abilities_.get(type);

	bool consume_energy = false;
	if (statuses_.TryBlockAbility(consume_energy)) {
		if (consume_energy)
			energy_.Change(-ability->energy_cost());
		return {false};
	}

	ActionResult result = ability->Use(*this, target, grid, refresh_ui);
	if (result.success)
		energy_.Change(-ability->energy_cost());

	GainRewardsFor(result.killed_entities);
	return result;
}

bool Robot::can_use_ability(AbilityType type) const {
	const Ability* ability = abilities_.get(type);
	if (ability == nullptr)
		return false;
	if (!energy_.can_change(-ability->energy_cost()))
		return false;
	return true;
}

bool Robot::can_use_ability(AbilityType type, const Cell& target_cell) const {
	const Ability* ability = abilities_.get(type);
	if (ability == nullptr)
		return false;
	if (!ability->CanUseOn(*this, target_cell))
		return false;
	if (!energy_.can_change(-ability->energy_cost()))
		return false;
	return true;
}
