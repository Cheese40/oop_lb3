#include "command.h"

#include <sstream>
#include <unordered_map>

#include "abilities/ability_name.h"
#include "parser/coordinate_parser.h"

const std::unordered_map<std::string, CommandType> Command::kConsoleCommands = {
	{"exit", CommandType::kExit},
	{"freeze", CommandType::kFreeze},
	{"delay", CommandType::kToggleDelay},
	{"add_exp", CommandType::kAddExp},
	{"set_level", CommandType::kSetLevel},
	{"change_hp", CommandType::kChangeHp},
	{"change_energy", CommandType::kChangeEnergy},
	{"change_move_points", CommandType::kChangeMovePoints},
	{"kill", CommandType::kKill},
	{"kill_all_npc", CommandType::kKillAllNpc},
	{"kill_player", CommandType::kKillPlayer},
	{"reveal_map", CommandType::kRevealMap},
	{"hide_map", CommandType::kHideMap},
	{"make_passable", CommandType::kMakePassable},
	{"make_impassable", CommandType::kMakeImpassable},
	{"spawn_enemy", CommandType::kSpawnEnemy},
	{"spawn_ally", CommandType::kSpawnAlly},
	{"spawn_enemy_factory", CommandType::kSpawnEnemyFactory},
	{"spawn_ally_factory", CommandType::kSpawnAllyFactory},
	{"use_ability", CommandType::kUseAbility},
	{"use_ability_at", CommandType::kUseAbilityAt},
	{"learn_ability", CommandType::kLearnAbility},
	{"upgrade_ability", CommandType::kUpgradeAbility}};

CommandCategory Command::CategoryFor(CommandType type) {
	switch (type) {
		case CommandType::kMoveUp:
		case CommandType::kMoveDown:
		case CommandType::kMoveLeft:
		case CommandType::kMoveRight:
			return CommandCategory::kMove;

		case CommandType::kEndTurn:
		case CommandType::kExit:
		case CommandType::kFreeze:
		case CommandType::kToggleDelay:
			return CommandCategory::kGameControl;

		case CommandType::kKill:
		case CommandType::kKillAllNpc:
		case CommandType::kKillPlayer:
			return CommandCategory::kKill;

		case CommandType::kAddExp:
		case CommandType::kSetLevel:
		case CommandType::kChangeHp:
		case CommandType::kChangeEnergy:
		case CommandType::kChangeMovePoints:
			return CommandCategory::kStats;

		case CommandType::kSpawnEnemy:
		case CommandType::kSpawnAlly:
		case CommandType::kSpawnEnemyFactory:
		case CommandType::kSpawnAllyFactory:
			return CommandCategory::kSpawn;

		case CommandType::kRevealMap:
		case CommandType::kHideMap:
		case CommandType::kMakePassable:
		case CommandType::kMakeImpassable:
			return CommandCategory::kMap;

		case CommandType::kUseAbility:
		case CommandType::kUseAbilityAt:
		case CommandType::kLearnAbility:
		case CommandType::kUpgradeAbility:
			return CommandCategory::kAbility;

		default:
			return CommandCategory::kNone;
	}
}

Command::ArgsNeeded Command::ArgsNeededFor(CommandType type) {
	switch (type) {
		case CommandType::kKill:
		case CommandType::kMakePassable:
		case CommandType::kMakeImpassable:
			return ArgsNeeded::kPosition;

		case CommandType::kSpawnEnemy:
		case CommandType::kSpawnAlly:
		case CommandType::kSpawnEnemyFactory:
		case CommandType::kSpawnAllyFactory:
		case CommandType::kSetLevel:
		case CommandType::kAddExp:
		case CommandType::kChangeHp:
		case CommandType::kChangeEnergy:
		case CommandType::kChangeMovePoints:
			return ArgsNeeded::kValueAndPosition;

		case CommandType::kUseAbility:
		case CommandType::kLearnAbility:
		case CommandType::kUpgradeAbility:
			return ArgsNeeded::kAbility;

		case CommandType::kUseAbilityAt:
			return ArgsNeeded::kAbilityAndPosition;

		default:
			return ArgsNeeded::kNone;
	}
}

void Command::Validate(ArgsNeeded expected) {
	if (type_ == CommandType::kNone) {
		category_ = CommandCategory::kNone;
		return;
	}

	category_ = CategoryFor(type_);

	ArgsNeeded actual = ArgsNeededFor(type_);
	if (actual != expected) {
		type_ = CommandType::kNone;
		category_ = CommandCategory::kNone;
	}
}

Command::Command(const std::string& line) {
	Parse(line);
}

Command::Command(CommandType type) : type_(type) {
	Validate(ArgsNeeded::kNone);
}

Command::Command(CommandType type, Coordinate position)
	: type_(type), position_(position) {
	Validate(ArgsNeeded::kPosition);
}

Command::Command(CommandType type, int value, Coordinate position)
	: type_(type), value_(value), position_(position) {
	Validate(ArgsNeeded::kValueAndPosition);
}

Command::Command(CommandType type, AbilityType ability)
	: type_(type), ability_(ability) {
	Validate(ArgsNeeded::kAbility);
}

Command::Command(CommandType type, AbilityType ability, Coordinate position)
	: type_(type), position_(position), ability_(ability) {
	Validate(ArgsNeeded::kAbilityAndPosition);
}

void Command::Parse(const std::string& line) {
	std::istringstream stream(line);

	std::string command;
	stream >> command;

	auto name_and_type = kConsoleCommands.find(command);

	if (name_and_type == kConsoleCommands.end()) {
		category_ = CommandCategory::kNone;
		type_ = CommandType::kNone;
		return;
	}

	type_ = name_and_type->second;
	category_ = CategoryFor(type_);

	bool error = false;
	switch (ArgsNeededFor(type_)) {
		case ArgsNeeded::kNone:
			break;
		case ArgsNeeded::kPosition: {
			std::string position;
			if (!(stream >> position) ||
				!CoordinateParser::Parse(position, position_))
				error = true;
			break;
		}
		case ArgsNeeded::kValueAndPosition: {
			std::string position;
			if (!(stream >> value_ >> position) ||
				!CoordinateParser::Parse(position, position_))
				error = true;
			break;
		}
		case ArgsNeeded::kAbility: {
			std::string ability_name;
			if (!(stream >> ability_name))
				error = true;
			else
				ability_ = AbilityName::FromString(ability_name);
			if (ability_ == AbilityType::kCount ||
				(type_ == CommandType::kUseAbility &&
				 (ability_ == AbilityType::kTeleport ||
				  ability_ == AbilityType::kRangedStrike)))
				error = true;
			break;
		}
		case ArgsNeeded::kAbilityAndPosition: {
			std::string ability_name;
			std::string position;
			if (!(stream >> ability_name >> position))
				error = true;
			else {
				ability_ = AbilityName::FromString(ability_name);
				if (ability_ == AbilityType::kCount ||
					!CoordinateParser::Parse(position, position_))
					error = true;
			}
			break;
		}
	}

	if (error) {
		category_ = CommandCategory::kNone;
		type_ = CommandType::kNone;
	}
}
