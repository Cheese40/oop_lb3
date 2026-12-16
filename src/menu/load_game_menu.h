#ifndef MENU_LOAD_GAME_MENU_H_
#define MENU_LOAD_GAME_MENU_H_

#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>

#include "save/save_service.h"

class LoadGameMenu {
public:
	using LoadCallback = std::function<std::string(const std::string&)>;

private:
	LoadCallback load_callback_;

	std::vector<SaveInfo> saves_;
	std::vector<std::string> entries_;
	int selected_ = 0;
	std::string error_;

	ftxui::Component menu_;
	ftxui::Component root_;

	void LoadSelected();

public:
	explicit LoadGameMenu(LoadCallback load_callback);
	ftxui::Component root() const { return root_; }
	void OnShow();
};

#endif
