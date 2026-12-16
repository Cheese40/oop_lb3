#ifndef GRAPHICS_INTERACTIVE_PANELS_H_
#define GRAPHICS_INTERACTIVE_PANELS_H_

#include <functional>
#include <string>
#include <cstddef>
#include <utility>

#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

#include "world/world.h"
#include "component_storage.h"

class Cell;
class Command;

class InteractivePanels {
private:
	class EntityInfoVisitor;
	class StatusInfoVisitor;

	enum class ComponentIndex {
		kCommandInput,
		kPlayerPanel,
		kCellPanel,
		kEntityPanel,
		kHelpPanel,
		kCount
	};

	const World& world_;
	std::function<const Cell*()> selected_cell_getter_;
	ftxui::Component root_;
	ComponentStorage<ComponentIndex,
					 static_cast<std::size_t>(ComponentIndex::kCount)>
		interactive_elements_;
	std::string command_;
	CommandCallback console_callback_;
	int stage_index_ = 0;
	int stage_count_ = 0;
	std::string move_keys_ = "w,a,s,d";
	std::string end_turn_key_ = "e";

	ftxui::Element EntityInfo(const Entity* entity) const;

	void CreateCommandInput();
	void CreatePlayerPanel();
	void CreateCellPanel();
	void CreateEntityPanel();
	void CreateHelpPanel();

public:
	InteractivePanels(const World& world,
					  std::function<const Cell*()> selected_cell_getter)
		: world_(world),
		  selected_cell_getter_(std::move(selected_cell_getter)),
		  root_(ftxui::Container::Vertical({})) {
		CreateCommandInput();
		CreatePlayerPanel();
		CreateCellPanel();
		CreateEntityPanel();
		CreateHelpPanel();
	}

	void set_console_command_callback(CommandCallback console_callback) {
		console_callback_ = console_callback;
	}

	bool is_input_focused() const {
		return interactive_elements_[ComponentIndex::kCommandInput]->Focused();
	}
	ftxui::Element help_panel() const {
		return interactive_elements_[ComponentIndex::kHelpPanel]->Render();
	}
	ftxui::Element cell_panel() const {
		return interactive_elements_[ComponentIndex::kCellPanel]->Render();
	}
	ftxui::Element player_panel() const {
		return interactive_elements_[ComponentIndex::kPlayerPanel]->Render();
	}
	ftxui::Element entity_panel() const {
		return interactive_elements_[ComponentIndex::kEntityPanel]->Render();
	}
	void SetStageInfo(int stage_index, int stage_count) {
		stage_index_ = stage_index;
		stage_count_ = stage_count;
	}
	void SetControlHints(std::string move_keys, std::string end_turn_key) {
		move_keys_ = std::move(move_keys);
		end_turn_key_ = std::move(end_turn_key);
	}

	ftxui::Element turn_panel() const {
		std::string stage = std::to_string(stage_index_ + 1);
		if (stage_count_ > 0)
			stage += "/" + std::to_string(stage_count_);
		return ftxui::text("stage " + stage + "   turn " +
						   std::to_string(world_.turn_counter()));
	}

	ftxui::Component command_component() const {
		return interactive_elements_[ComponentIndex::kCommandInput];
	}
	const ftxui::Component& root_component() const { return root_; }
};

#endif
