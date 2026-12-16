#include "ability_panels.h"

#include <string>

#include "ftxui/screen/color.hpp"

#include "abilities/ability_name.h"
#include "collapsible_window.h"
#include "entities/player.h"
#include "world/world.h"
#include "color_config.h"

AbilityPanels::AbilityPanels(const World& world)
	: world_(world), root_(ftxui::Container::Vertical({})) {
	CreateAbilitiesPanel();
	CreateUpgradePanel();
}

void AbilityPanels::CreateAbilitiesPanel() {
	ftxui::Component list = ftxui::Container::Vertical({});

	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		AbilityType type = static_cast<AbilityType>(i);

		ftxui::ButtonOption option;
		option.transform = [this, type](const ftxui::EntryState&) {
			return RenderAbilityButton(type);
		};

		ftxui::Component button = ftxui::Button(
			"",
			[this, type] {
				if (select_ability_callback_)
					select_ability_callback_(type);
			},
			option);

		ability_buttons_.push_back(button);
		list->Add(button);
	}

	ftxui::Component panel =
		CollapsibleWindow::Create(" abilities ", list, false, true);

	interactive_elements_[ComponentIndex::kAbilitiesPanel] = panel;
	root_->Add(panel);
}

void AbilityPanels::CreateUpgradePanel() {
	ftxui::Component list = ftxui::Container::Vertical({});

	for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
		AbilityType type = static_cast<AbilityType>(i);

		ftxui::ButtonOption option;
		option.transform = [this, type](const ftxui::EntryState&) {
			return RenderUpgradeButton(type);
		};

		ftxui::Component button = ftxui::Button(
			"",
			[this, type] {
				if (!command_callback_)
					return;

				const AbilitySet& abilities = world_.player()->abilities();
				if (abilities.can_learn(type))
					command_callback_(
						Command(CommandType::kLearnAbility, type));
				else if (abilities.can_upgrade(type))
					command_callback_(
						Command(CommandType::kUpgradeAbility, type));
			},
			option);

		upgrade_buttons_.push_back(button);
		list->Add(button);
	}

	ftxui::Component renderer = ftxui::Renderer(list, [this] {
		ftxui::Elements buttons;
		for (const auto& button : upgrade_buttons_)
			buttons.push_back(button->Render());

		return ftxui::vbox(
			{CollapsibleWindow::Padding(ftxui::text(
				 "points: " +
				 std::to_string(world_.player()->abilities().points()))),
			 ftxui::separatorLight(),
			 CollapsibleWindow::Padding(ftxui::vbox(buttons))});
	});

	ftxui::Component panel =
		CollapsibleWindow::Create(" upgrade ", renderer, false);

	interactive_elements_[ComponentIndex::kUpgradePanel] = panel;
	root_->Add(panel);
}

ftxui::Element AbilityPanels::RenderAbilityButton(AbilityType type) const {
	Player* player = world_.player();

	const Ability* ability = player->abilities().get(type);
	if (ability == nullptr)
		return ftxui::emptyElement();

	int level = player->abilities().level(type);
	if (level < 0)
		return ftxui::emptyElement();

	int cost = ability->energy_cost();
	bool can_use = player->can_use_ability(type);
	bool selected =
		ability_selected_callback_ && ability_selected_callback_(type);

	ftxui::Element text =
		ftxui::text("(" + std::to_string(cost) + ") " + AbilityName::Of(type) +
					" lvl " + std::to_string(level));

	if (selected)
		text = text | ftxui::color(color_config::kSelected);
	else if (can_use)
		text = text | ftxui::color(color_config::kAvailable);
	else
		text = text | ftxui::color(color_config::kDisabled);
	return text;
}

ftxui::Element AbilityPanels::RenderUpgradeButton(AbilityType type) const {
	const AbilitySet& abilities = world_.player()->abilities();
	int cost = abilities.next_cost(type);

	if (cost < 0)
		return ftxui::emptyElement();

	int level = abilities.level(type);
	int points = abilities.points();

	std::string label;
	if (level < 0)
		label = "(" + std::to_string(cost) + ") " + "learn " +
				AbilityName::Of(type);
	else
		label = "(" + std::to_string(cost) + ") " + std::to_string(level) +
				"->" + std::to_string(level + 1) + " " + AbilityName::Of(type);

	if (points < cost)
		return ftxui::text(label) | ftxui::color(color_config::kDisabled);
	else
		return ftxui::text(label) | ftxui::color(color_config::kAvailable);
}
