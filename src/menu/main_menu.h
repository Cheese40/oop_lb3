#ifndef MENU_MAIN_MENU_H_
#define MENU_MAIN_MENU_H_

#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>

class MainMenu {
private:
	enum class Action {
		kContinue,
		kNewGame,
		kLoad,
		kQuit
	};

	std::function<std::string()> continue_callback_;
	std::function<void()> new_game_callback_;
	std::function<void()> load_callback_;
	std::function<void()> quit_callback_;

	std::vector<std::string> entries_;
	std::vector<Action> actions_;
	int selected_ = 0;
	bool continue_available_ = false;

	ftxui::Component menu_;
	std::string error_;
	std::string notice_;
	bool show_notice_ = false;
	ftxui::Component notice_button_;
	ftxui::Component root_;

	void Activate();

public:
	MainMenu(std::function<std::string()> continue_callback,
			 std::function<void()> new_game_callback,
			 std::function<void()> load_callback,
			 std::function<void()> quit_callback);
	ftxui::Component root() const { return root_; }
	void OnShow(bool continue_available);
	void ShowNotice(std::string notice);
};

#endif
