#include "game_session.h"

#include <string>
#include <utility>

#include <ftxui/component/event.hpp>

#include "command_executor/command.h"
#include "entities/player.h"
#include "game/game_outcome.h"
#include "world/world.h"

GameSession::GameSession(std::unique_ptr<IGame> game, KeyBindings key_bindings,
						 FramePump frame_pump,
						 std::function<void()> pause_callback,
						 std::function<void()> exit_callback)
	: game_(std::move(game)),
	  key_bindings_(std::move(key_bindings)),
	  frame_pump_(std::move(frame_pump)),
	  pause_callback_(std::move(pause_callback)),
	  exit_callback_(std::move(exit_callback)) {
	graphics_ = std::make_unique<Graphics>(game_->world());
	graphics_->SetStageInfo(game_->stage_index(), game_->stage_count());
	graphics_->SetControlHints(
		key_bindings_.KeyFor(CommandType::kMoveUp) + "," +
			key_bindings_.KeyFor(CommandType::kMoveLeft) + "," +
			key_bindings_.KeyFor(CommandType::kMoveDown) + "," +
			key_bindings_.KeyFor(CommandType::kMoveRight),
		key_bindings_.KeyFor(CommandType::kEndTurn));
	interface_ = BuildInterface();
}

bool GameSession::Execute(const Command& command) {
	return game_->Execute(command, [this](int delay) {
		RefreshUi(delay);
	});
}

bool GameSession::ProcessCommand(const Command& command) {
	ignore_input_ = true;
	Execute(command);

	if (game_->AdvanceIfCleared()) {
		if (game_->outcome() != GameOutcome::kPlaying) {
			if (game_->outcome() == GameOutcome::kLost)
				game_->world().player()->RevealMap();
			graphics_->EndGame(game_->outcome() == GameOutcome::kWon);
			RefreshUi(0);
			return true;
		}
		graphics_->SetStageInfo(game_->stage_index(), game_->stage_count());
		graphics_->OnLevelChanged();
	}

	ignore_input_ = false;
	return true;
}

void GameSession::RefreshUi(int delay) {
	if (frame_pump_)
		frame_pump_(delay);
}

ftxui::Component GameSession::BuildInterface() {
	auto console_callback = [this](const Command& command) {
		if (ignore_input_)
			return;
		ProcessCommand(command);
	};

	ftxui::Component interface =
		graphics_->PrepareInterface(console_callback, [this] {
			if (exit_callback_)
				exit_callback_();
		});

	return ftxui::CatchEvent(interface, [this](ftxui::Event event) {
		if (event == ftxui::Event::Escape) {
			if (!ignore_input_ && pause_callback_)
				pause_callback_();
			return true;
		}

		const std::string& input_str = event.input();

		if (input_str == "\x1b[200~") {
			is_pasting_active_ = true;
			return true;
		}
		if (input_str == "\x1b[201~") {
			is_pasting_active_ = false;
			return true;
		}

		if (graphics_->is_input_focused()) {
			if (ignore_input_ && event == ftxui::Event::Return)
				return true;
			return false;
		}

		if (is_pasting_active_)
			return true;

		if (event.is_character()) {
			if (ignore_input_)
				return true;

			CommandType type = key_bindings_.Find(event.input());
			if (type == CommandType::kNone)
				return false;
			return ProcessCommand(Command(type));
		}

		return false;
	});
}
