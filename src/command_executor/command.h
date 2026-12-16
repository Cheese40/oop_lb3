#ifndef COMMAND_EXECUTOR_COMMAND_H_
#define COMMAND_EXECUTOR_COMMAND_H_

#include <string>
#include <unordered_map>

#include "types/types.h"

enum class CommandType {
	kNone,
	kMoveRight,
	kMoveLeft,
	kMoveUp,
	kMoveDown,
	kEndTurn,
	kExit,
	kFreeze,
	kToggleDelay,
	kAddExp,
	kSetLevel,
	kChangeHp,
	kChangeEnergy,
	kChangeMovePoints,
	kKill,
	kKillAllNpc,
	kKillPlayer,
	kRevealMap,
	kHideMap,
	kSpawnEnemy,
	kSpawnAlly,
	kSpawnEnemyFactory,
	kSpawnAllyFactory,
	kMakePassable,
	kMakeImpassable,
	kUseAbility,
	kUseAbilityAt,
	kLearnAbility,
	kUpgradeAbility
};

enum class CommandCategory {
	kNone,
	kMove,
	kStats,
	kSpawn,
	kMap,
	kGameControl,
	kKill,
	kAbility
};

class Command {
private:
	enum class ArgsNeeded {
		kNone,
		kPosition,
		kValueAndPosition,
		kAbility,
		kAbilityAndPosition
	};
	static const std::unordered_map<std::string, CommandType> kConsoleCommands;

	CommandCategory category_ = CommandCategory::kNone;
	CommandType type_ = CommandType::kNone;

	int value_ = 0;
	Coordinate position_ = {0, 0};
	AbilityType ability_ = AbilityType::kCount;

	static CommandCategory CategoryFor(CommandType type);
	static ArgsNeeded ArgsNeededFor(CommandType type);
	void Validate(ArgsNeeded expected);

	void Parse(const std::string& line);

public:
	explicit Command(const std::string& line);
	Command(CommandType type, int value, Coordinate position);
	Command(CommandType type, Coordinate position);
	explicit Command(CommandType type);
	Command(CommandType type, AbilityType ability, Coordinate position);
	explicit Command(CommandType type, AbilityType ability);

	CommandCategory category() const { return category_; }
	CommandType type() const { return type_; }
	int value() const { return value_; }
	Coordinate position() const { return position_; }
	AbilityType ability() const { return ability_; }
};

#endif
