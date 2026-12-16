#include "pause_menu.h"

#include <utility>

#include <ftxui/component/component_options.hpp>
#include <ftxui/dom/elements.hpp>

#include "graphics/color_config.h"
#include "menu/menu_style.h"

PauseMenu::PauseMenu(std::function<void()> resume_callback,
					 std::function<void()> load_callback,
					 std::function<void()> exit_callback,
					 std::function<void(const std::string&)> save_callback)
	: resume_callback_(std::move(resume_callback)),
	  load_callback_(std::move(load_callback)),
	  exit_callback_(std::move(exit_callback)),
	  save_callback_(std::move(save_callback)) {
	ftxui::InputOption input_option;
	input_option.multiline = false;
	input_option.on_enter = [this] {
		Save();
	};
	input_option.transform = [](ftxui::InputState state) {
		ftxui::Element content;
		if (state.focused) {
			if (state.is_placeholder)
				content = state.element | ftxui::color(color_config::kSelected);
			else
				content =
					state.element | ftxui::color(color_config::kInputText);
		} else {
			content = state.element | ftxui::color(color_config::kAvailable);
		}
		return ftxui::window(ftxui::text(" save name "),
							 ftxui::hbox(ftxui::text(" "), content));
	};
	name_input_ = ftxui::Input(&name_, "optional", input_option);

	save_button_ = menu_style::Button("save", [this] {
		Save();
	});
	load_button_ = menu_style::Button("load", [this] {
		if (load_callback_)
			load_callback_();
	});
	exit_button_ = menu_style::Button("exit to menu", [this] {
		if (exit_callback_)
			exit_callback_();
	});
	resume_button_ = menu_style::Button("resume", [this] {
		if (resume_callback_)
			resume_callback_();
	});

	body_ = ftxui::Container::Vertical({name_input_, save_button_, load_button_,
										exit_button_, resume_button_});

	root_ = ftxui::Renderer(body_, [this] {
		ftxui::Elements rows;
		rows.push_back(name_input_->Render());
		if (!message_.empty())
			rows.push_back(ftxui::text(message_) |
						   ftxui::color(message_is_error_
											? color_config::kNegative
											: color_config::kPositive));
		rows.push_back(ftxui::separatorLight());
		rows.push_back(save_button_->Render());
		rows.push_back(load_button_->Render());
		rows.push_back(exit_button_->Render());
		rows.push_back(resume_button_->Render());
		return ftxui::window(ftxui::text(" paused "), ftxui::vbox(rows)) |
			   ftxui::center;
	});
}

void PauseMenu::Save() {
	if (save_callback_)
		save_callback_(name_);
}

void PauseMenu::OnShow() {
	message_.clear();
	message_is_error_ = false;
	name_input_->TakeFocus();
}

void PauseMenu::SetMessage(std::string message, bool is_error) {
	message_ = std::move(message);
	message_is_error_ = is_error;
}
