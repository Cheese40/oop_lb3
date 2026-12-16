#include "collapsible_window.h"

#include <memory>

#include <ftxui/component/component_options.hpp>

ftxui::Element CollapsibleWindow::Padding(ftxui::Element element) {
	ftxui::Element side =
		ftxui::emptyElement() | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 1);
	return ftxui::hbox({
		side,
		element,
		side,
	});
}

ftxui::Component CollapsibleWindow::Create(std::string label,
										   ftxui::Component content,
										   bool default_hide,
										   bool need_padding) {
	if (need_padding) {
		content = ftxui::Renderer(content, [content] {
			return Padding(content->Render());
		});
	}
	content = ftxui::Renderer(content, [content] {
		return ftxui::vbox(ftxui::separatorLight(), content->Render());
	});

	std::shared_ptr<bool> is_visible = std::make_shared<bool>(!default_hide);

	ftxui::ButtonOption option;
	option.transform = [is_visible, label](const ftxui::EntryState) {
		return ftxui::text((*is_visible ? " ⮞ " : " ⮟ ") + label);
	};

	ftxui::Component button = ftxui::Button(
		"",
		[is_visible]() {
			*is_visible = !*is_visible;
		},
		option);

	ftxui::Component maybe_content = ftxui::Maybe(content, is_visible.get());
	ftxui::Component container =
		ftxui::Container::Vertical({button, maybe_content});

	return ftxui::Renderer(container, [button, maybe_content] {
		return ftxui::window(button->Render(), maybe_content->Render());
	});
}
