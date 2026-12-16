#ifndef MENU_MENU_STYLE_H_
#define MENU_MENU_STYLE_H_

#include <functional>
#include <string>

#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>

namespace menu_style {
ftxui::MenuOption VerticalMenu();
ftxui::Component Button(std::string label, std::function<void()> on_click);
ftxui::Component ActivateOnClick(ftxui::Component menu,
								 std::function<void()> on_click);
}  // namespace menu_style

#endif
