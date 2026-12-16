#ifndef GRAPHICS_COLLAPSIBLE_WINDOW_H_
#define GRAPHICS_COLLAPSIBLE_WINDOW_H_

#include <string>

#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

class CollapsibleWindow {
private:
	CollapsibleWindow() = delete;

public:
	static ftxui::Element Padding(ftxui::Element element);

	static ftxui::Component Create(std::string label, ftxui::Component content,
								   bool default_hide = true,
								   bool need_padding = false);
};

#endif