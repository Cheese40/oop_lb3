#include "turn_manager.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <vector>
#include <utility>

#include "abilities/ability.h"
#include "entities/entity_visitor.h"
#include "entities/entity.h"
#include "entities/robot.h"
#include "entities/player.h"
#include "entities/factory.h"
#include "game_grid/game_grid.h"
#include "graphics/animation_config.h"
#include "types/random.h"
#include "world/world.h"

class TurnManager::TurnVisitor : public EntityVisitor {
private:
	TurnManager& turn_manager_;
	World& world_;
	ScreenCallback refresh_ui_;

public:
	TurnVisitor(TurnManager& turn_manager, World& world,
				ScreenCallback refresh_ui)
		: turn_manager_(turn_manager),
		  world_(world),
		  refresh_ui_(std::move(refresh_ui)) {}

	void Visit(Robot& robot) override {
		if (!robot.is_alive())
			return;

		turn_manager_.ProcessRobotTurn(&robot, world_, refresh_ui_);
		robot.RecoverAfterStep();
		if (!robot.is_alive()) {
			world_.RemoveFromGrid(&robot);
			refresh_ui_(0);
		}
	}

	void Visit(Player&) override {}

	void Visit(Factory& factory) override {
		if (!factory.is_alive())
			return;

		turn_manager_.ProcessFactoryTurn(&factory, world_, refresh_ui_);
		factory.RecoverAfterStep();
	}
};

void TurnManager::EndTurn(World& world, ScreenCallback refresh_ui) {
	world.RemoveDeadEntities();
	world.player()->RecoverAfterStep();
	world.UpdateCellStatuses();
	world.IncreaseTurnCounter();

	if (!world.is_frozen()) {
		if (!animations_enabled_)
			refresh_ui = [](int) {};

		std::vector<Entity*> turn_entities = world.entities();

		TurnVisitor visitor{*this, world, refresh_ui};

		for (Entity* entity : turn_entities)
			entity->Accept(visitor);

		world.RemoveDeadEntities();
	}
}

void TurnManager::ProcessRobotTurn(Robot* robot, World& world,
								   ScreenCallback refresh_ui) {
	while (true) {
		RobotAction action =
			robot->ChooseAction(world.entities(), world.random());

		switch (action.type) {
			case RobotActionType::kPass:
				return;

			case RobotActionType::kLearnAbility:
				if (!RobotLearnAbility(robot, world.random()))
					return;
				break;

			case RobotActionType::kUpgradeAbility:
				if (!RobotUpgradeAbility(robot, world.random()))
					return;
				break;

			case RobotActionType::kUseAbility:
				if (!RobotUseAbility(robot, world, refresh_ui))
					return;
				break;

			case RobotActionType::kMoveToPosition:
				if (!RobotMoveToPos(robot, world, action.target, refresh_ui))
					return;
				break;

			case RobotActionType::kRandomMove:
				if (!RobotRandomMove(robot, world, refresh_ui))
					return;
				break;
		}
	}
}

bool TurnManager::RobotLearnAbility(Robot* robot, Random& random) {
	std::vector<AbilityType> options = robot->abilities().available_to_learn();
	if (options.empty())
		return false;
	AbilityType type = options[random.Index(options.size())];
	return robot->abilities().Learn(type);
}

bool TurnManager::RobotUpgradeAbility(Robot* robot, Random& random) {
	std::vector<AbilityType> options =
		robot->abilities().available_to_upgrade();
	if (options.empty())
		return false;
	AbilityType type = options[random.Index(options.size())];
	return robot->abilities().Upgrade(type);
}

bool TurnManager::RobotUseAbility(Robot* robot, World& world,
								  ScreenCallback refresh_ui) {
	std::vector<AbilityType> options = robot->available_to_use();
	if (options.empty())
		return false;

	AbilityType type = options[world.random().Index(options.size())];
	const Ability* ability = robot->abilities().get(type);
	if (ability == nullptr)
		return false;

	ScreenCallback animation = [](int) {};

	if (type == AbilityType::kHeal) {
		if (world.player()->can_see(robot->position()))
			animation = refresh_ui;
		return world.UseAbility(*robot, type, robot->position(), animation);
	}

	if (type == AbilityType::kTeleport) {
		Coordinate pos = robot->position();
		int range = ability->range();
		const GameGrid& grid = world.grid();

		std::vector<Coordinate> targets;
		for (const Coordinate& target : pos.RingAt(range)) {
			if (grid.is_pos_available(target))
				targets.push_back(target);
		}

		if (targets.empty())
			return false;

		Coordinate target = targets[world.random().Index(targets.size())];

		if (world.player()->can_see(pos) || world.player()->can_see(target))
			animation = refresh_ui;

		return world.UseAbility(*robot, type, target, animation);
	}

	return false;
}

bool TurnManager::RobotMoveToPos(Robot* robot, World& world, Coordinate target,
								 ScreenCallback refresh_ui) {
	if (!world.grid().is_pos_valid(target))
		return false;

	bool move_flag = false;
	while (robot->position() != target) {
		Coordinate start_pos = robot->position();

		int dx = target.x - start_pos.x;
		int dy = target.y - start_pos.y;

		int dx_abs = std::abs(dx);
		int dy_abs = std::abs(dy);
		bool horizontal = dx_abs > dy_abs;
		if (dx_abs == dy_abs)
			horizontal = world.random().Chance(50);

		dx = std::clamp(dx, -1, 1);
		dy = std::clamp(dy, -1, 1);

		bool result = true;
		if (horizontal) {
			if (!world.MoveRobot(robot, dx, 0))
				result = world.MoveRobot(robot, 0, dy);
		} else {
			if (!world.MoveRobot(robot, 0, dy))
				result = world.MoveRobot(robot, dx, 0);
		}

		if (!result)
			break;
		move_flag = true;

		if (world.player()->can_see(start_pos) ||
			world.player()->can_see(robot->position()))
			refresh_ui(animation_config::kStandardDelay);
	}
	return move_flag;
}

bool TurnManager::RobotRandomMove(Robot* robot, World& world,
								  ScreenCallback refresh_ui) {
	static constexpr std::array<Coordinate, 4> directions = {
		{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}};
	Coordinate start_pos = robot->position();
	int direction_idx = world.random().Int(0, 3);
	int start_idx = direction_idx;
	Coordinate dir = directions[direction_idx];

	const GameGrid& grid = world.grid();
	while (!grid.is_pos_available(start_pos.Shifted(dir.x, dir.y))) {
		direction_idx = (direction_idx + 1) % 4;
		if (start_idx == direction_idx)
			return false;
		dir = directions[direction_idx];
	}

	if (!world.MoveRobot(robot, dir.x, dir.y))
		return false;

	if (world.player()->can_see(start_pos) ||
		world.player()->can_see(robot->position()))
		refresh_ui(animation_config::kStandardDelay);
	return true;
}

void TurnManager::ProcessFactorySpawn(Factory* factory, World& world,
									  ScreenCallback refresh_ui) {
	std::vector<Coordinate> available_positions;
	Coordinate cur_pos = factory->position();
	int size = factory->size();

	const GameGrid& grid = world.grid();
	for (int d = 0; d < size; d++) {
		if (grid.is_pos_available(cur_pos.Shifted(d, -1)))
			available_positions.push_back(cur_pos.Shifted(d, -1));

		if (grid.is_pos_available(cur_pos.Shifted(d, size)))
			available_positions.push_back(cur_pos.Shifted(d, size));

		if (grid.is_pos_available(cur_pos.Shifted(-1, d)))
			available_positions.push_back(cur_pos.Shifted(-1, d));

		if (grid.is_pos_available(cur_pos.Shifted(size, d)))
			available_positions.push_back(cur_pos.Shifted(size, d));
	}

	if (available_positions.empty())
		return;

	std::size_t rand_index = world.random().Index(available_positions.size());
	Coordinate spawn_pos = available_positions.at(rand_index);
	world.AddEntity(factory->SpawnRobot(spawn_pos));
	if (world.player()->can_see(spawn_pos))
		refresh_ui(animation_config::kStandardDelay);
}

void TurnManager::ProcessFactoryTurn(Factory* factory, World& world,
									 ScreenCallback refresh_ui) {
	FactoryAction action = factory->ChooseAction();

	switch (action) {
		case FactoryAction::kSpawn:
			ProcessFactorySpawn(factory, world, refresh_ui);
			break;
		case FactoryAction::kPass:
			break;
	}
}
