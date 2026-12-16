#ifndef GRAPHICS_GRAPHICS_H_
#define GRAPHICS_GRAPHICS_H_

#include <functional>
#include <optional>
#include <string>

#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

#include "map_panel.h"
#include "interactive_panels.h"
#include "ability_panels.h"

class World;
class Cell;

class Graphics {
private:
	ftxui::Component root_;
	const World& world_;
	MapPanel map_;
	InteractivePanels interactive_;
	AbilityPanels ability_panels_;

	ftxui::Component command_slot_;
	ftxui::Component exit_slot_;
	bool show_command_ = true;
	bool show_exit_ = false;
	bool won_ = false;

	const Cell* selected_cell_ = nullptr;
	std::optional<AbilityType> selected_ability_;

	std::function<void()> exit_callback_;

	void SelectAbility(AbilityType type);

	ftxui::Element RenderInterface();
	void CreateExitButton();

public:
	explicit Graphics(const World& world);

	ftxui::Component PrepareInterface(CommandCallback console_command_callback,
									  std::function<void()> exit_callback);
	void EndGame(bool won);
	void OnLevelChanged();
	void SetStageInfo(int stage_index, int stage_count);
	void SetControlHints(std::string move_keys, std::string end_turn_key);

	bool is_input_focused() const { return interactive_.is_input_focused(); }
};

#endif
