#include "new_game_menu.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <utility>

#include <ftxui/dom/elements.hpp>

#include "game/game_factory_config.h"
#include "game/game_mode_name.h"
#include "graphics/color_config.h"
#include "level/level_loader.h"
#include "level/level_loader_config.h"
#include "menu/menu_style.h"

namespace {
GameMode ModeFromIndex(int index) {
	switch (index) {
		case 0:
			return GameMode::kFixed;
		case 1:
			return GameMode::kRandom;
		case 2:
			return GameMode::kEndless;
		default:
			return GameMode::kFixed;
	}
}

}  // namespace

NewGameMenu::NewGameMenu(StartCallback start_callback)
	: start_callback_(std::move(start_callback)) {
	mode_entries_ = {
		GameModeName::ToName(GameMode::kFixed),
		GameModeName::ToName(GameMode::kRandom) + " (" +
			std::to_string(game_factory_config::kRandomStageCount) + " stages)",
		GameModeName::ToName(GameMode::kEndless)};

	ftxui::MenuOption mode_option = menu_style::VerticalMenu();
	mode_option.on_change = [this] {
		show_levels_ = ModeFromIndex(mode_selected_) == GameMode::kFixed;
		error_.clear();
	};
	mode_menu_ = ftxui::Menu(&mode_entries_, &mode_selected_, mode_option);

	ftxui::MenuOption level_option = menu_style::VerticalMenu();
	level_option.on_change = [this] {
		error_.clear();
	};
	level_menu_ = ftxui::Menu(&level_entries_, &level_selected_, level_option);

	level_column_ = ftxui::Renderer(level_menu_, [this] {
		if (level_entries_.empty())
			return ftxui::text("no level files") |
				   ftxui::color(color_config::kNegative);
		return level_menu_->Render();
	});
	level_slot_ = ftxui::Maybe(level_column_, &show_levels_);

	start_button_ = menu_style::Button("start", [this] {
		Start();
	});

	ftxui::Component column_container =
		ftxui::Container::Horizontal({mode_menu_, level_slot_});
	body_ = ftxui::Container::Vertical({column_container, start_button_});

	root_ = ftxui::Renderer(body_, [this] {
		ftxui::Elements column_elements;
		column_elements.push_back(mode_menu_->Render());
		if (show_levels_) {
			column_elements.push_back(ftxui::separatorLight());
			column_elements.push_back(level_slot_->Render());
		}

		ftxui::Elements rows;
		rows.push_back(ftxui::hbox(column_elements));
		rows.push_back(ftxui::separatorLight());
		rows.push_back(start_button_->Render());
		if (!error_.empty())
			rows.push_back(ftxui::paragraph(error_) |
						   ftxui::color(color_config::kNegative));
		return ftxui::window(ftxui::text(" new game "), ftxui::vbox(rows)) |
			   ftxui::center;
	});
}

void NewGameMenu::LoadLevels() {
	level_files_ =
		LevelLoader::ListFiles(level_loader_config::kLevelsDirectory);
	level_entries_.clear();
	for (const std::string& path : level_files_)
		level_entries_.push_back(std::filesystem::path(path).stem().string());
	if (level_selected_ >= static_cast<int>(level_entries_.size()))
		level_selected_ = 0;
}

void NewGameMenu::Start() {
	error_.clear();
	GameMode mode = ModeFromIndex(mode_selected_);
	std::string level_path;

	if (mode == GameMode::kFixed) {
		if (level_files_.empty()) {
			error_ = "no level files found";
			return;
		}
		if (level_selected_ < 0 ||
			level_selected_ >= static_cast<int>(level_files_.size())) {
			error_ = "no level selected";
			return;
		}
		level_path = level_files_[static_cast<std::size_t>(level_selected_)];
	}

	if (start_callback_)
		error_ = start_callback_(mode, level_path);
}

void NewGameMenu::OnShow() {
	error_.clear();
	LoadLevels();
	show_levels_ = ModeFromIndex(mode_selected_) == GameMode::kFixed;
	mode_menu_->TakeFocus();
}
