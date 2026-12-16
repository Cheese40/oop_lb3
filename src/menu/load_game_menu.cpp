#include "load_game_menu.h"

#include <cstddef>
#include <utility>

#include <ftxui/dom/elements.hpp>

#include "graphics/color_config.h"
#include "menu/menu_style.h"
#include "save/save_config.h"

LoadGameMenu::LoadGameMenu(LoadCallback load_callback)
	: load_callback_(std::move(load_callback)) {
	ftxui::MenuOption option = menu_style::VerticalMenu();
	option.on_change = [this] {
		error_.clear();
	};
	option.on_enter = [this] {
		LoadSelected();
	};
	option.elements_infix = [] {
		return ftxui::separatorLight();
	};
	menu_ = menu_style::ActivateOnClick(
		ftxui::Menu(&entries_, &selected_, option), [this] {
			LoadSelected();
		});

	root_ = ftxui::Renderer(menu_, [this] {
		ftxui::Elements rows;
		rows.push_back(ftxui::separatorLight());
		if (entries_.empty()) {
			rows.push_back(ftxui::text("no saved levels"));
		} else {
			rows.push_back(menu_->Render());
		}
		if (!error_.empty()) {
			rows.push_back(ftxui::separatorLight());
			rows.push_back(ftxui::paragraph(error_) |
						   ftxui::color(color_config::kNegative));
		}
		return ftxui::window(ftxui::text(" saved levels "), ftxui::vbox(rows)) |
			   ftxui::center;
	});
}

void LoadGameMenu::LoadSelected() {
	if (selected_ < 0 || selected_ >= static_cast<int>(saves_.size()))
		return;

	const SaveInfo& save = saves_[static_cast<std::size_t>(selected_)];
	if (!save.valid) {
		error_ = save.error;
		return;
	}

	if (load_callback_)
		error_ = load_callback_(save.path);
}

void LoadGameMenu::OnShow() {
	saves_ = SaveService::List(save_config::kSavesDirectory);
	entries_.clear();
	for (const SaveInfo& save : saves_) {
		std::string entry = save.name;
		if (save.valid && !save.saved_at.empty())
			entry += "  " + save.saved_at.substr(0, 16);
		if (!save.valid)
			entry += "  [invalid]";
		entries_.push_back(std::move(entry));
	}

	selected_ = 0;
	error_.clear();
	if (!entries_.empty())
		menu_->TakeFocus();
}
