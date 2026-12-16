#ifndef COMMAND_EXECUTOR_COMMAND_EXECUTOR_H_
#define COMMAND_EXECUTOR_COMMAND_EXECUTOR_H_

#include "types/types.h"

class World;
class TurnManager;
class Command;

class CommandExecutor {
private:
	static bool ExecuteMove(const Command& command, World& world);
	static bool ExecuteStatModifiers(const Command& command, World& world);
	static bool ExecuteSpawn(const Command& command, World& world);
	static bool ExecuteMapActions(const Command& command, World& world);
	static bool ExecuteGameControl(const Command& command, World& world,
								   TurnManager& turn_manager,
								   ScreenCallback refresh_ui);
	static bool ExecuteKill(const Command& command, World& world);
	static bool ExecuteAbility(const Command& command, World& world,
							   ScreenCallback refresh_ui);

public:
	static bool Execute(const Command& command, World& world,
						TurnManager& turn_manager, ScreenCallback refresh_ui);
};

#endif