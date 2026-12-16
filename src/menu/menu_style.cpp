#include "menu_style.h"

#include <functional>
#include <memory>
#include <utility>

#include <ftxui/component/app.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/box.hpp>

#include "graphics/color_config.h"

namespace {
ftxui::Element StyleEntry(ftxui::Element element, bool highlighted) {
	return element | ftxui::color(highlighted ? color_config::kSelected
											  : color_config::kAvailable);
}

class MenuButton : public ftxui::ComponentBase {
public:
	MenuButton(std::string label, std::function<void()> on_click)
		: label_(std::move(label)), on_click_(std::move(on_click)) {}

	bool OnEvent(ftxui::Event event) override {
		if (event == ftxui::Event::Return) {
			Click();
			return true;
		}
		if (!event.is_mouse() || event.mouse().button != ftxui::Mouse::Left ||
			event.mouse().motion != ftxui::Mouse::Pressed ||
			!box_.Contain(event.mouse().x, event.mouse().y))
			return false;
		if (!CaptureMouse(event))
			return false;
		TakeFocus();
		Click();
		return true;
	}

	ftxui::Element OnRender() override {
		return StyleEntry(ftxui::text(label_), Focused()) | ftxui::focus |
			   ftxui::reflect(box_);
	}

	bool Focusable() const override { return true; }

private:
	void Click() {
		if (on_click_)
			ftxui::App::PostEventOrExecute(on_click_);
	}

	std::string label_;
	std::function<void()> on_click_;
	ftxui::Box box_;
};

class ClickActivation : public ftxui::ComponentBase {
public:
	ClickActivation(ftxui::Component menu, std::function<void()> on_click)
		: on_click_(std::move(on_click)) {
		Add(std::move(menu));
	}

	bool OnEvent(ftxui::Event event) override {
		const bool handled = ComponentBase::OnEvent(event);
		if (handled && event.is_mouse() &&
			event.mouse().button == ftxui::Mouse::Left &&
			event.mouse().motion == ftxui::Mouse::Pressed && on_click_)
			ftxui::App::PostEventOrExecute(on_click_);
		return handled;
	}

private:
	std::function<void()> on_click_;
};
}  // namespace

ftxui::MenuOption menu_style::VerticalMenu() {
	ftxui::MenuOption option = ftxui::MenuOption::Vertical();
	option.entries_option.transform = [](const ftxui::EntryState& state) {
		return StyleEntry(ftxui::text(state.label), state.active);
	};
	return option;
}

ftxui::Component menu_style::Button(std::string label,
									std::function<void()> on_click) {
	return std::make_shared<MenuButton>(std::move(label), std::move(on_click));
}

ftxui::Component menu_style::ActivateOnClick(ftxui::Component menu,
											 std::function<void()> on_click) {
	return std::make_shared<ClickActivation>(std::move(menu),
											 std::move(on_click));
}
