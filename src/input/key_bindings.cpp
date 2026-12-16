#include "key_bindings.h"

#include <array>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
struct CommandDefinition {
	const char* name;
	CommandType type;
	const char* default_key;
};

constexpr std::array<CommandDefinition, 5> kCommands = {{
	{"move_up", CommandType::kMoveUp, "w"},
	{"move_down", CommandType::kMoveDown, "s"},
	{"move_left", CommandType::kMoveLeft, "a"},
	{"move_right", CommandType::kMoveRight, "d"},
	{"end_turn", CommandType::kEndTurn, "e"},
}};

std::string Trim(std::string_view text) {
	std::size_t begin = 0;
	while (begin < text.size() &&
		   std::isspace(static_cast<unsigned char>(text[begin])))
		++begin;

	std::size_t end = text.size();
	while (end > begin &&
		   std::isspace(static_cast<unsigned char>(text[end - 1])))
		--end;

	return std::string(text.substr(begin, end - begin));
}

std::size_t SymbolCount(std::string_view text) {
	std::size_t count = 0;
	for (unsigned char byte : text) {
		if ((byte & 0xC0) != 0x80)
			++count;
	}
	return count;
}

bool IsAsciiLetter(char symbol) {
	return (symbol >= 'a' && symbol <= 'z') || (symbol >= 'A' && symbol <= 'Z');
}

char ToLowerAscii(char symbol) {
	if (symbol >= 'A' && symbol <= 'Z')
		return static_cast<char>(symbol - 'A' + 'a');
	return symbol;
}

#ifdef _WIN32
std::wstring ToWide(const std::string& text) {
	int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
									 static_cast<int>(text.size()), nullptr, 0);
	if (length <= 0)
		return {};

	std::wstring result(static_cast<std::size_t>(length), L'\0');
	MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
						static_cast<int>(text.size()), result.data(), length);
	return result;
}

HKL ActiveKeyboardLayout() {
	HWND foreground = GetForegroundWindow();
	if (foreground != nullptr) {
		DWORD thread_id = GetWindowThreadProcessId(foreground, nullptr);
		HKL layout = GetKeyboardLayout(thread_id);
		if (layout != nullptr)
			return layout;
	}
	return GetKeyboardLayout(0);
}

SHORT VirtualKeyFor(wchar_t symbol) {
	HKL current_layout = ActiveKeyboardLayout();
	SHORT mapping = VkKeyScanExW(symbol, current_layout);
	if (mapping != -1)
		return mapping;

	int layout_count = GetKeyboardLayoutList(0, nullptr);
	if (layout_count <= 0)
		return -1;

	std::vector<HKL> layouts(static_cast<std::size_t>(layout_count));
	layout_count = GetKeyboardLayoutList(layout_count, layouts.data());
	for (int i = 0; i < layout_count; ++i) {
		if (layouts[static_cast<std::size_t>(i)] == current_layout)
			continue;

		mapping = VkKeyScanExW(symbol, layouts[static_cast<std::size_t>(i)]);
		if (mapping != -1)
			return mapping;
	}

	return -1;
}
#endif

std::string CanonicalKey(const std::string& key) {
	if (key.size() == 1 && IsAsciiLetter(key.front()))
		return std::string(1, ToLowerAscii(key.front()));

#ifdef _WIN32
	std::wstring wide_key = ToWide(key);
	if (wide_key.size() == 1) {
		SHORT mapping = VirtualKeyFor(wide_key.front());
		if (mapping != -1) {
			int virtual_key = static_cast<unsigned char>(mapping & 0xFF);
			if (virtual_key >= 'A' && virtual_key <= 'Z')
				return std::string(1,
								   static_cast<char>(virtual_key - 'A' + 'a'));
			return "vk:" + std::to_string(virtual_key);
		}
	}
#endif

	return key;
}

CommandType TypeFromName(std::string_view name) {
	for (const CommandDefinition& command : kCommands) {
		if (name == command.name)
			return command.type;
	}
	return CommandType::kNone;
}

const char* NameOf(CommandType type) {
	for (const CommandDefinition& command : kCommands) {
		if (command.type == type)
			return command.name;
	}
	return "";
}
}  // namespace

KeyBindings KeyBindings::Default() {
	KeyBindings bindings;
	for (const CommandDefinition& command : kCommands) {
		std::string error;
		bindings.Add(command.type, command.default_key, error);
	}
	return bindings;
}

KeyBindingsLoadResult KeyBindings::Load(const std::string& path) {
	std::ifstream stream(path);
	if (!stream)
		return {false, path + ": cannot open file", Default()};

	std::ostringstream buffer;
	buffer << stream.rdbuf();
	std::string text = buffer.str();

	const std::string bom = "\xEF\xBB\xBF";
	if (text.compare(0, bom.size(), bom) == 0)
		text.erase(0, bom.size());

	auto failure = [&path](const std::string& message) {
		return KeyBindingsLoadResult{false, path + ": " + message, Default()};
	};

	std::unordered_map<CommandType, std::string> configured;
	std::istringstream lines(text);
	std::string line;
	int line_number = 0;
	while (std::getline(lines, line)) {
		++line_number;
		std::string trimmed = Trim(line);
		if (trimmed.empty() || trimmed.front() == '#')
			continue;

		std::size_t delimiter = trimmed.find('=');
		if (delimiter == std::string::npos)
			return failure("line " + std::to_string(line_number) +
						   ": expected 'command = key'");

		std::string command_name = Trim(trimmed.substr(0, delimiter));
		std::string key = Trim(trimmed.substr(delimiter + 1));
		if (command_name.empty())
			return failure("line " + std::to_string(line_number) +
						   ": command name is required");
		if (key.empty())
			return failure("line " + std::to_string(line_number) +
						   ": key is required");

		CommandType type = TypeFromName(command_name);
		if (type == CommandType::kNone)
			return failure("line " + std::to_string(line_number) +
						   ": unknown command '" + command_name + "'");
		if (configured.find(type) != configured.end())
			return failure("line " + std::to_string(line_number) +
						   ": duplicate command '" + command_name + "'");
		if (SymbolCount(key) != 1)
			return failure("line " + std::to_string(line_number) +
						   ": key must contain exactly one character");

		configured.emplace(type, key);
	}

	for (const CommandDefinition& command : kCommands) {
		if (configured.find(command.type) == configured.end())
			return failure("missing binding for '" + std::string(command.name) +
						   "'");
	}

	KeyBindings bindings;
	for (const CommandDefinition& command : kCommands) {
		std::string error;
		if (!bindings.Add(command.type, configured.at(command.type), error))
			return failure(error);
	}

	return {true, "", std::move(bindings)};
}

CommandType KeyBindings::Find(const std::string& key) const {
	auto it = commands_by_key_.find(CanonicalKey(key));
	return it == commands_by_key_.end() ? CommandType::kNone : it->second;
}

std::string KeyBindings::KeyFor(CommandType type) const {
	auto it = keys_by_command_.find(type);
	return it == keys_by_command_.end() ? std::string() : it->second;
}

bool KeyBindings::Add(CommandType type, const std::string& key,
					  std::string& error) {
	auto inserted = commands_by_key_.emplace(CanonicalKey(key), type);
	if (!inserted.second) {
		auto existing = keys_by_command_.find(inserted.first->second);
		std::string existing_key =
			existing == keys_by_command_.end() ? "?" : existing->second;

		error = "keys '" + existing_key + "' and '" + key +
				"' are assigned to both '" +
				std::string(NameOf(inserted.first->second)) + "' and '" +
				std::string(NameOf(type)) + "'";
		return false;
	}

	keys_by_command_[type] = key;
	return true;
}
