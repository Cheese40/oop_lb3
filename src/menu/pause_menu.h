#ifndef MENU_PAUSE_MENU_H_
#define MENU_PAUSE_MENU_H_

#include <functional>
#include <string>

#include <ftxui/component/component.hpp>

class PauseMenu {
private:
	std::function<void()> resume_callback_;
	std::function<void()> load_callback_;
	std::function<void()> exit_callback_;
	std::function<void(const std::string&)> save_callback_;

	std::string name_;
	std::string message_;
	bool message_is_error_ = false;

	ftxui::Component name_input_;
	ftxui::Component save_button_;
	ftxui::Component load_button_;
	ftxui::Component exit_button_;
	ftxui::Component resume_button_;
	ftxui::Component body_;
	ftxui::Component root_;

	void Save();

public:
	PauseMenu(std::function<void()> resume_callback,
			  std::function<void()> load_callback,
			  std::function<void()> exit_callback,
			  std::function<void(const std::string&)> save_callback);
	ftxui::Component root() const { return root_; }
	void OnShow();
	void SetMessage(std::string message, bool is_error);
};

#endif
