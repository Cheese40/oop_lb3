#include "graphics.h"

#include <utility>

#include "world/world.h"
#include "entities/player.h"
#include "game_grid/game_grid.h"
#include "game_grid/cell.h"
#include "types/types.h"
#include "command_executor/command.h"
#include "color_config.h"

Graphics::Graphics(const World& world)
	: root_(ftxui::Container::Vertical({})),
	  world_(world),
	  map_(world),
	  interactive_(world,
				   [this] {
					   return selected_cell_;
				   }),
	  ability_panels_(world) {
	root_->Add(map_.root_component());
	root_->Add(interactive_.root_component());
	root_->Add(ability_panels_.root_component());
	command_slot_ =
		ftxui::Maybe(interactive_.command_component(), &show_command_);
	CreateExitButton();
	root_->Add(command_slot_);
	root_->Add(exit_slot_);

	OnLevelChanged();
}

void Graphics::CreateExitButton() {
	ftxui::ButtonOption option;
	option.transform = [this](const ftxui::EntryState&) {
		return ftxui::window(ftxui::text(won_ ? " victory " : " game over "),
							 ftxui::text(" main menu ") | ftxui::center |
								 ftxui::color(color_config::kAvailable));
	};

	ftxui::Component button = ftxui::Button(
		"main menu",
		[this] {
			if (exit_callback_)
				exit_callback_();
		},
		option);
	exit_slot_ = ftxui::Maybe(ftxui::Renderer(button,
											  [button] {
												  return button->Render() |
														 ftxui::center;
											  }),
							  &show_exit_);
}

void Graphics::SelectAbility(AbilityType type) {
	if (!world_.player()->can_use_ability(type))
		return;

	if (selected_ability_ == type)
		selected_ability_.reset();
	else
		selected_ability_ = type;
}

ftxui::Element Graphics::RenderInterface() {
	ftxui::Elements left_panel;

	left_panel.push_back(map_.panel());
	left_panel.push_back(interactive_.turn_panel());

	left_panel.push_back(command_slot_->Render());
	left_panel.push_back(exit_slot_->Render());

	ftxui::Elements info_column_1;

	info_column_1.push_back(interactive_.player_panel());
	info_column_1.push_back(ability_panels_.upgrade_panel());
	info_column_1.push_back(ability_panels_.abilities_panel());

	ftxui::Elements info_column_2;

	info_column_2.push_back(interactive_.cell_panel());
	info_column_2.push_back(interactive_.entity_panel());
	info_column_2.push_back(interactive_.help_panel() | ftxui::notflex);

	return ftxui::hbox(ftxui::vbox(left_panel), ftxui::vbox(info_column_1),
					   ftxui::vbox(info_column_2)) |
		   ftxui::center;
}

ftxui::Component Graphics::PrepareInterface(
	CommandCallback console_command_callback,
	std::function<void()> exit_callback) {
	exit_callback_ = std::move(exit_callback);
	interactive_.set_console_command_callback(console_command_callback);
	ability_panels_.set_command_callback(console_command_callback);

	ability_panels_.set_ability_selected_callback([this](AbilityType type) {
		return selected_ability_ == type;
	});
	ability_panels_.set_select_ability_callback([this](AbilityType type) {
		SelectAbility(type);
	});
	map_.set_selected_ability_callback([this]() {
		return selected_ability_.value_or(AbilityType::kCount);
	});
	map_.set_select_callback(
		[this, console_command_callback](const Cell* cell) {
			if (selected_ability_) {
				Command command(CommandType::kUseAbilityAt, *selected_ability_,
								cell->position());
				selected_ability_.reset();
				console_command_callback(command);
			} else
				selected_cell_ = cell;
		});

	auto render_interface_wrapper = [this] {
		return RenderInterface();
	};

	return ftxui::Renderer(root_, render_interface_wrapper);
}

void Graphics::SetStageInfo(int stage_index, int stage_count) {
	interactive_.SetStageInfo(stage_index, stage_count);
}

void Graphics::SetControlHints(std::string move_keys,
							   std::string end_turn_key) {
	interactive_.SetControlHints(std::move(move_keys), std::move(end_turn_key));
}

void Graphics::EndGame(bool won) {
	show_command_ = false;
	show_exit_ = true;
	won_ = won;
}

void Graphics::OnLevelChanged() {
	map_.Rebuild();
	show_command_ = true;
	show_exit_ = false;
	won_ = false;
	selected_ability_.reset();
	selected_cell_ = &world_.grid().cell(world_.player()->position());
}
