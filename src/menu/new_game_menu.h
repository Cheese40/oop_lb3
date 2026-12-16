#ifndef MENU_NEW_GAME_MENU_H_
#define MENU_NEW_GAME_MENU_H_

#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>

#include "game/game_mode.h"

class NewGameMenu {
public:
	using StartCallback =
		std::function<std::string(GameMode, const std::string&)>;

private:
	StartCallback start_callback_;

	std::vector<std::string> mode_entries_;
	std::vector<std::string> level_files_;
	std::vector<std::string> level_entries_;
	int mode_selected_ = 0;
	int level_selected_ = 0;
	bool show_levels_ = true;
	std::string error_;

	ftxui::Component mode_menu_;
	ftxui::Component level_menu_;
	ftxui::Component level_column_;
	ftxui::Component level_slot_;
	ftxui::Component start_button_;
	ftxui::Component body_;
	ftxui::Component root_;

	void LoadLevels();
	void Start();

public:
	explicit NewGameMenu(StartCallback start_callback);
	ftxui::Component root() const { return root_; }
	void OnShow();
};

#endif
