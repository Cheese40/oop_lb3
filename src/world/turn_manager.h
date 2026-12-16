#ifndef WORLD_TURN_MANAGER_H_
#define WORLD_TURN_MANAGER_H_

#include "types/types.h"

class World;
class Robot;
class Factory;
class Random;

class TurnManager {
private:
	class TurnVisitor;

	bool animations_enabled_ = true;

	void ProcessRobotTurn(Robot* robot, World& world,
						  ScreenCallback refresh_ui);
	bool RobotMoveToPos(Robot* robot, World& world, Coordinate target,
						ScreenCallback refresh_ui);
	bool RobotRandomMove(Robot* robot, World& world, ScreenCallback refresh_ui);
	bool RobotLearnAbility(Robot* robot, Random& random);
	bool RobotUpgradeAbility(Robot* robot, Random& random);
	bool RobotUseAbility(Robot* robot, World& world, ScreenCallback refresh_ui);

	void ProcessFactoryTurn(Factory* factory, World& world,
							ScreenCallback refresh_ui);
	void ProcessFactorySpawn(Factory* factory, World& world,
							 ScreenCallback refresh_ui);

public:
	void ToggleAnimations() { animations_enabled_ = !animations_enabled_; }
	void EndTurn(World& world, ScreenCallback refresh_ui);
};

#endif