#ifndef INPUT_KEY_BINDINGS_H_
#define INPUT_KEY_BINDINGS_H_

#include <string>
#include <unordered_map>

#include "command_executor/command.h"

class KeyBindings;
struct KeyBindingsLoadResult;

class KeyBindings {
public:
	static KeyBindings Default();
	static KeyBindingsLoadResult Load(const std::string& path);

	CommandType Find(const std::string& key) const;
	std::string KeyFor(CommandType type) const;

private:
	std::unordered_map<std::string, CommandType> commands_by_key_;
	std::unordered_map<CommandType, std::string> keys_by_command_;

	bool Add(CommandType type, const std::string& key, std::string& error);
};

struct KeyBindingsLoadResult {
	bool success = true;
	std::string error;
	KeyBindings bindings;
};

#endif
