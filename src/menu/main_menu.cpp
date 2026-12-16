#include "main_menu.h"

#include <cstddef>
#include <utility>

#include <ftxui/dom/elements.hpp>

#include "graphics/color_config.h"
#include "menu/menu_style.h"

MainMenu::MainMenu(std::function<std::string()> continue_callback,
				   std::function<void()> new_game_callback,
				   std::function<void()> load_callback,
				   std::function<void()> quit_callback)
	: continue_callback_(std::move(continue_callback)),
	  new_game_callback_(std::move(new_game_callback)),
	  load_callback_(std::move(load_callback)),
	  quit_callback_(std::move(quit_callback)) {
	entries_ = {"continue", "new game", "load", "quit"};
	actions_ = {Action::kContinue, Action::kNewGame, Action::kLoad,
				Action::kQuit};

	ftxui::MenuOption option = menu_style::VerticalMenu();
	option.entries_option.transform = [this](const ftxui::EntryState& state) {
		if (state.index == 0 && !continue_available_)
			return ftxui::text(state.label) |
				   ftxui::color(color_config::kDisabled);
		return ftxui::text(state.label) |
			   ftxui::color(color_config::kAvailable);
	};
	option.on_enter = [this] {
		Activate();
	};
	menu_ = menu_style::ActivateOnClick(
		ftxui::Menu(&entries_, &selected_, option), [this] {
			Activate();
		});

	ftxui::Component content = ftxui::Renderer(menu_, [this] {
		ftxui::Elements rows;
		rows.push_back(menu_->Render());
		if (!error_.empty())
			rows.push_back(ftxui::paragraph(error_) |
						   ftxui::color(color_config::kNegative));
		return ftxui::window(ftxui::text(" main menu "), ftxui::vbox(rows)) |
			   ftxui::center;
	});

	notice_button_ = menu_style::Button("ok", [this] {
		show_notice_ = false;
	});
	ftxui::Component notice = ftxui::Renderer(notice_button_, [this] {
		return ftxui::window(ftxui::text(" key bindings "),
							 ftxui::vbox({
								 ftxui::paragraph(notice_),
								 ftxui::text("default controls are used") |
									 ftxui::color(color_config::kNegative),
								 ftxui::separatorLight(),
								 notice_button_->Render() | ftxui::center,
							 })) |
			   ftxui::center;
	});

	root_ = ftxui::Modal(content, notice, &show_notice_);
}

void MainMenu::Activate() {
	if (selected_ < 0 || selected_ >= static_cast<int>(actions_.size()))
		return;

	Action action = actions_[static_cast<std::size_t>(selected_)];
	if (action == Action::kContinue && !continue_available_)
		return;

	error_.clear();
	switch (action) {
		case Action::kContinue:
			if (continue_callback_)
				error_ = continue_callback_();
			break;
		case Action::kNewGame:
			if (new_game_callback_)
				new_game_callback_();
			break;
		case Action::kLoad:
			if (load_callback_)
				load_callback_();
			break;
		case Action::kQuit:
			if (quit_callback_)
				quit_callback_();
			break;
	}
}

void MainMenu::OnShow(bool continue_available) {
	continue_available_ = continue_available;
	error_.clear();
	selected_ = continue_available_ ? 0 : 1;
	menu_->TakeFocus();
}

void MainMenu::ShowNotice(std::string notice) {
	notice_ = std::move(notice);
	show_notice_ = true;
}
