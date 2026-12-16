#ifndef GRAPHICS_ABILITY_PANELS_H_
#define GRAPHICS_ABILITY_PANELS_H_

#include <vector>
#include <functional>
#include <utility>
#include <cstddef>

#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

#include "component_storage.h"
#include "command_executor/command.h"
#include "types/types.h"

class World;

class AbilityPanels {
private:
	enum class ComponentIndex {
		kAbilitiesPanel,
		kUpgradePanel,
		kCount
	};

	const World& world_;
	CommandCallback command_callback_;
	std::function<bool(AbilityType)> ability_selected_callback_;
	std::function<void(AbilityType)> select_ability_callback_;
	ftxui::Component root_;
	ComponentStorage<ComponentIndex,
					 static_cast<std::size_t>(ComponentIndex::kCount)>
		interactive_elements_;

	std::vector<ftxui::Component> ability_buttons_;
	std::vector<ftxui::Component> upgrade_buttons_;

	void CreateAbilitiesPanel();
	void CreateUpgradePanel();

	ftxui::Element RenderAbilityButton(AbilityType type) const;
	ftxui::Element RenderUpgradeButton(AbilityType type) const;

public:
	explicit AbilityPanels(const World& world);

	void set_command_callback(CommandCallback callback) {
		command_callback_ = std::move(callback);
	}
	void set_ability_selected_callback(
		std::function<bool(AbilityType)> callback) {
		ability_selected_callback_ = std::move(callback);
	}
	void set_select_ability_callback(
		std::function<void(AbilityType)> callback) {
		select_ability_callback_ = std::move(callback);
	}

	ftxui::Element abilities_panel() const {
		return interactive_elements_[ComponentIndex::kAbilitiesPanel]->Render();
	}
	ftxui::Element upgrade_panel() const {
		return interactive_elements_[ComponentIndex::kUpgradePanel]->Render();
	}

	const ftxui::Component& root_component() const { return root_; }
};

#endif