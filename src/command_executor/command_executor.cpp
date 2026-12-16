#include "command_executor.h"

#include "entities/entity.h"
#include "entities/player.h"
#include "world/world.h"
#include "world/turn_manager.h"
#include "game_grid/game_grid.h"
#include "command_executor/command.h"

bool CommandExecutor::ExecuteMove(const Command& command, World& world) {
	switch (command.type()) {
		case CommandType::kMoveRight:
			return world.MoveRobot(world.player(), 1, 0);
		case CommandType::kMoveLeft:
			return world.MoveRobot(world.player(), -1, 0);
		case CommandType::kMoveUp:
			return world.MoveRobot(world.player(), 0, -1);
		case CommandType::kMoveDown:
			return world.MoveRobot(world.player(), 0, 1);
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteStatModifiers(const Command& command,
										   World& world) {
	Coordinate pos = command.position();
	const GameGrid& grid = world.grid();
	Entity* target = grid.entity(pos);
	if (target == nullptr)
		return false;

	switch (command.type()) {
		case CommandType::kChangeHp: {
			int amount = command.value();
			if (amount > 0)
				return (target->Heal(amount) != 0);
			else if (target->TakeDamage(-amount) != 0) {
				if (!target->is_alive())
					world.RemoveFromGrid(target);
				return true;
			}
			return false;
		}
		case CommandType::kAddExp:
			return target->ChangeStat(StatType::kExp, command.value());
		case CommandType::kSetLevel:
			return target->SetStat(StatType::kLevel, command.value());
		case CommandType::kChangeEnergy:
			return target->ChangeStat(StatType::kEnergy, command.value());
		case CommandType::kChangeMovePoints:
			return target->ChangeStat(StatType::kMovePoints, command.value());
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteSpawn(const Command& command, World& world) {
	switch (command.type()) {
		case CommandType::kSpawnEnemy:
			return world.SpawnRobot(command.position(), command.value(), true);
		case CommandType::kSpawnAlly:
			return world.SpawnRobot(command.position(), command.value(), false);
		case CommandType::kSpawnEnemyFactory:
			return world.SpawnFactory(command.position(), command.value(),
									  true);
		case CommandType::kSpawnAllyFactory:
			return world.SpawnFactory(command.position(), command.value(),
									  false);
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteMapActions(const Command& command, World& world) {
	switch (command.type()) {
		case CommandType::kRevealMap:
			world.player()->RevealMap();
			return true;
		case CommandType::kHideMap:
			world.player()->HideMap();
			return true;
		case CommandType::kMakeImpassable:
			world.set_passability(command.position(), false);
			return true;
		case CommandType::kMakePassable:
			world.set_passability(command.position(), true);
			return true;
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteGameControl(const Command& command, World& world,
										 TurnManager& turn_manager,
										 ScreenCallback refresh_ui) {
	switch (command.type()) {
		case CommandType::kEndTurn:
			turn_manager.EndTurn(world, refresh_ui);
			return true;
		case CommandType::kExit:
			world.EndGame();
			return true;
		case CommandType::kFreeze:
			world.FreezeNpc();
			return true;
		case CommandType::kToggleDelay:
			turn_manager.ToggleAnimations();
			return true;
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteKill(const Command& command, World& world) {
	switch (command.type()) {
		case CommandType::kKill: {
			return world.Kill(command.position());
		}
		case CommandType::kKillAllNpc: {
			Player* player = world.player();

			for (Entity* entity : world.entities())
				if (entity != player)
					world.Kill(entity);

			return true;
		}
		case CommandType::kKillPlayer:
			return world.Kill(world.player());
		default:
			return false;
	}
}

bool CommandExecutor::ExecuteAbility(const Command& command, World& world,
									 ScreenCallback refresh_ui) {
	Player* player = world.player();

	switch (command.type()) {
		case CommandType::kLearnAbility:
			return player->abilities().Learn(command.ability());

		case CommandType::kUpgradeAbility:
			return player->abilities().Upgrade(command.ability());

		case CommandType::kUseAbility:
			return world.UseAbility(*player, command.ability(),
									player->position(), refresh_ui);

		case CommandType::kUseAbilityAt:
			return world.UseAbility(*player, command.ability(),
									command.position(), refresh_ui);

		default:
			return false;
	}
}

bool CommandExecutor::Execute(const Command& command, World& world,
							  TurnManager& turn_manager,
							  ScreenCallback refresh_ui) {
	if (command.type() == CommandType::kNone ||
		command.category() == CommandCategory::kNone)
		return false;

	switch (command.category()) {
		case CommandCategory::kMove:
			return ExecuteMove(command, world);
		case CommandCategory::kStats:
			return ExecuteStatModifiers(command, world);
		case CommandCategory::kSpawn:
			return ExecuteSpawn(command, world);
		case CommandCategory::kMap:
			return ExecuteMapActions(command, world);
		case CommandCategory::kGameControl:
			return ExecuteGameControl(command, world, turn_manager, refresh_ui);
		case CommandCategory::kKill:
			return ExecuteKill(command, world);
		case CommandCategory::kAbility:
			return ExecuteAbility(command, world, refresh_ui);
		default:
			return false;
	}
}