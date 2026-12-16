#ifndef GAME_CONTROLLER_GAME_SESSION_H_
#define GAME_CONTROLLER_GAME_SESSION_H_

#include <functional>
#include <memory>

#include <ftxui/component/component.hpp>

#include "game/igame.h"
#include "graphics/graphics.h"
#include "input/key_bindings.h"

class Command;

class GameSession {
public:
	using FramePump = std::function<void(int)>;

private:
	std::unique_ptr<IGame> game_;
	KeyBindings key_bindings_;
	FramePump frame_pump_;
	std::function<void()> pause_callback_;
	std::function<void()> exit_callback_;
	std::unique_ptr<Graphics> graphics_;
	ftxui::Component interface_;

	bool ignore_input_ = false;
	bool is_pasting_active_ = false;

	ftxui::Component BuildInterface();
	void RefreshUi(int delay);
	bool Execute(const Command& command);
	bool ProcessCommand(const Command& command);

public:
	GameSession(std::unique_ptr<IGame> game, KeyBindings key_bindings,
				FramePump frame_pump, std::function<void()> pause_callback,
				std::function<void()> exit_callback);
	ftxui::Component component() const { return interface_; }
	IGame& game() { return *game_; }
	const IGame& game() const { return *game_; }
};

#endif
