#include "interactive_panels.h"

#include <ftxui/component/component_options.hpp>
#include "ftxui/screen/color.hpp"

#include "abilities/ability_name.h"
#include "entities/entity.h"
#include "entities/robot.h"
#include "entities/player.h"
#include "entities/factory.h"
#include "entities/const_entity_visitor.h"
#include "statuses/interfaces/const_status_visitor.h"
#include "statuses/implementation/burning_status.h"
#include "statuses/implementation/overload_status.h"
#include "statuses/implementation/shield_status.h"
#include "statuses/implementation/slowdown_status.h"
#include "game_grid/cell.h"
#include "parser/coordinate_parser.h"
#include "command_executor/command.h"
#include "collapsible_window.h"
#include "status_name.h"
#include "color_config.h"

void InteractivePanels::CreateCommandInput() {
	ftxui::InputOption option;
	option.transform = [](ftxui::InputState state) {
		ftxui::Element text;
		if (state.focused) {
			if (state.is_placeholder)
				text = state.element | ftxui::color(color_config::kSelected);
			else
				text = state.element | ftxui::color(color_config::kInputText);
		} else
			text = state.element | ftxui::color(color_config::kAvailable);
		return ftxui::window(ftxui::text(" command line "),
							 ftxui::hbox(ftxui::text(" "), text));
	};

	option.on_enter = [this] {
		std::string tmp = command_;
		command_.clear();
		if (console_callback_)
			console_callback_(Command(tmp));
	};
	ftxui::Component command_input =
		ftxui::Input(&command_, "Enter command...", option);
	interactive_elements_[ComponentIndex::kCommandInput] = command_input;
}

class InteractivePanels::StatusInfoVisitor : public ConstStatusVisitor {
private:
	std::string result_;

public:
	void Visit(const SlowdownStatus& status) override {
		result_ = StatusName::Emoji(status.type()) + " " +
				  StatusName::Name(status.type()) + " (" +
				  std::to_string(status.turns_left()) + " turn(s))";
	}

	void Visit(const OverloadStatus& status) override {
		result_ = StatusName::Emoji(status.type()) + " " +
				  StatusName::Name(status.type());
	}

	void Visit(const BurningStatus& status) override {
		result_ = StatusName::Emoji(status.type()) + " " +
				  StatusName::Name(status.type()) + " (" +
				  std::to_string(status.turns_left()) + " turn(s):" + " -" +
				  std::to_string(status.damage_per_turn()) + ")";
	}

	void Visit(const ShieldStatus& status) override {
		result_ = StatusName::Emoji(status.type()) + " " +
				  StatusName::Name(status.type()) + " (+" +
				  std::to_string(status.remaining()) + ")";
	}

	const std::string& result() const { return result_; }
};

class InteractivePanels::EntityInfoVisitor : public ConstEntityVisitor {
private:
	ftxui::Element result_ = ftxui::emptyElement();

	ftxui::Element RenderLevel(int current) const {
		return ftxui::hbox(ftxui::text("level: "),
						   ftxui::text(std::to_string(current)) |
							   ftxui::color(color_config::kStatLevel));
	}
	ftxui::Element RenderExp(int current, int max) const {
		return ftxui::hbox(
			ftxui::text("exp: "),
			ftxui::text(std::to_string(current) + "/" + std::to_string(max)) |
				ftxui::color(color_config::kStatLevel));
	}
	ftxui::Element RenderHp(int current, int max) const {
		return ftxui::hbox(
			ftxui::text("hp: "),
			ftxui::text(std::to_string(current) + "/" + std::to_string(max)) |
				ftxui::color(color_config::kStatHp));
	}
	ftxui::Element RenderEnergy(int current, int max) const {
		return ftxui::hbox(
			ftxui::text("energy: "),
			ftxui::text(std::to_string(current) + "/" + std::to_string(max)) |
				ftxui::color(color_config::kStatEnergy));
	}
	ftxui::Element RenderMovePoints(int current, int max) const {
		return ftxui::hbox(
			ftxui::text("move_points: "),
			ftxui::text(std::to_string(current) + "/" + std::to_string(max)) |
				ftxui::color(color_config::kStatMovePoints));
	}
	ftxui::Element RenderAttack(int current) const {
		return ftxui::hbox(ftxui::text("attack: "),
						   ftxui::text(std::to_string(current)) |
							   ftxui::color(color_config::kStatAttack));
	}
	ftxui::Element RenderTurnBeforeSpawn(int current) const {
		return ftxui::hbox(ftxui::text("next spawn in: "),
						   ftxui::text(std::to_string(current)));
	}
	ftxui::Element RenderStatuses(const Robot& robot) const {
		ftxui::Elements lines;
		for (const auto& status : robot.statuses().all()) {
			StatusInfoVisitor visitor;
			status->Accept(visitor);
			lines.push_back(ftxui::text(visitor.result()));
		}
		return ftxui::vbox(lines);
	}

public:
	EntityInfoVisitor() = default;

	void Visit(const Robot& robot) override {
		ftxui::Elements lines;
		lines.push_back(
			ftxui::text(robot.is_enemy() ? "side: enemy" : "side: ally"));
		lines.push_back(ftxui::text("type: robot"));
		lines.push_back(RenderLevel(robot.level()));
		lines.push_back(RenderExp(robot.exp(), robot.exp_for_upgrade()));
		lines.push_back(RenderHp(robot.hp(), robot.max_hp()));
		lines.push_back(RenderAttack(robot.attack_power()));

		ftxui::Elements abilities;
		for (int i = 0; i < static_cast<int>(AbilityType::kCount); ++i) {
			AbilityType type = static_cast<AbilityType>(i);
			const Ability* ability = robot.abilities().get(type);
			if (ability == nullptr)
				continue;
			abilities.push_back(
				ftxui::text(AbilityName::Of(type) + " lvl " +
							std::to_string(robot.abilities().level(type))));
		}

		ftxui::Elements blocks;
		blocks.push_back(CollapsibleWindow::Padding(ftxui::vbox(lines)));
		if (!abilities.empty()) {
			blocks.push_back(ftxui::separatorLight());
			blocks.push_back(
				CollapsibleWindow::Padding(ftxui::vbox(abilities)));
		}
		if (!robot.statuses().all().empty()) {
			blocks.push_back(ftxui::separatorLight());
			blocks.push_back(CollapsibleWindow::Padding(RenderStatuses(robot)));
		}
		result_ = ftxui::vbox(blocks);
	}

	void Visit(const Player& player) override {
		ftxui::Elements lines;
		lines.push_back(RenderLevel(player.level()));
		lines.push_back(RenderExp(player.exp(), player.exp_for_upgrade()));
		lines.push_back(RenderHp(player.hp(), player.max_hp()));
		lines.push_back(RenderEnergy(player.energy(), player.max_energy()));
		lines.push_back(
			RenderMovePoints(player.move_points(), player.max_move_points()));
		lines.push_back(RenderAttack(player.attack_power()));

		ftxui::Elements blocks;
		blocks.push_back(CollapsibleWindow::Padding(ftxui::vbox(lines)));
		if (!player.statuses().all().empty()) {
			blocks.push_back(ftxui::separatorLight());
			blocks.push_back(
				CollapsibleWindow::Padding(RenderStatuses(player)));
		}
		result_ = ftxui::vbox(blocks);
	}

	void Visit(const Factory& factory) override {
		ftxui::Elements lines;
		lines.push_back(
			ftxui::text(factory.is_enemy() ? "side: enemy" : "side: ally"));
		lines.push_back(ftxui::text("type: factory"));
		lines.push_back(RenderLevel(factory.level()));
		lines.push_back(RenderHp(factory.hp(), factory.max_hp()));
		lines.push_back(RenderTurnBeforeSpawn(factory.turns_before_spawn()));
		result_ = CollapsibleWindow::Padding(ftxui::vbox(lines));
	}

	ftxui::Element result() const { return result_; }
};

ftxui::Element InteractivePanels::EntityInfo(const Entity* entity) const {
	if (entity == nullptr)
		return ftxui::emptyElement();

	EntityInfoVisitor visitor;
	entity->Accept(visitor);
	return visitor.result();
}

void InteractivePanels::CreatePlayerPanel() {
	ftxui::Component player =
		CollapsibleWindow::Create(" player ", ftxui::Renderer([this] {
									  return EntityInfo(world_.player());
								  }),
								  false);
	interactive_elements_[ComponentIndex::kPlayerPanel] = player;
	root_->Add(player);
}

void InteractivePanels::CreateEntityPanel() {
	ftxui::Component entity = CollapsibleWindow::Create(
		" entity ", ftxui::Renderer([this]() {
			const Cell* cell = selected_cell_getter_();
			if (cell == nullptr)
				return ftxui::emptyElement();
			return EntityInfo(cell->entity());
		}),
		false);
	entity = ftxui::Renderer(entity, [this, entity]() {
		const Cell* selected_cell = selected_cell_getter_();
		if (selected_cell == nullptr || selected_cell->entity() == nullptr ||
			selected_cell->entity() == world_.player() ||
			!world_.player()->is_visible(selected_cell->position())) {
			return ftxui::emptyElement();
		}
		return entity->Render();
	});

	interactive_elements_[ComponentIndex::kEntityPanel] = entity;
	root_->Add(entity);
}

void InteractivePanels::CreateHelpPanel() {
	auto help_panel = [this]() {
		return ftxui::vbox(
			ftxui::text("keyboard commands:") | ftxui::hcenter,
			ftxui::separatorLight(),
			ftxui::hbox(ftxui::text(" move - " + move_keys_ + " "),
						ftxui::separatorLight(),
						ftxui::text(" end_turn - " + end_turn_key_)),
			ftxui::separatorLight(),
			ftxui::text("console commands") | ftxui::hcenter,
			ftxui::separatorLight(),
			ftxui::hbox(
				ftxui::vbox(ftxui::text(" add_exp <amount> <pos>"),
							ftxui::text(" set_level <value> <pos>"),
							ftxui::text(" change_hp <amount> <pos>"),
							ftxui::text(" change_energy <amount> <pos>"),
							ftxui::text(" change_move_points <amount> <pos>"),
							ftxui::text(" spawn_enemy <level> <pos>"),
							ftxui::text(" spawn_ally <level> <pos>"),
							ftxui::text(" spawn_enemy_factory <level> <pos>"),
							ftxui::text(" spawn_ally_factory <level> <pos>"),
							ftxui::text(" make_passable <pos>"),
							ftxui::text(" make_impassable <pos>")),
				ftxui::separatorLight(),
				ftxui::vbox(
					ftxui::text(" use_ability <ability>"),
					ftxui::text(" use_ability_at <ability> <pos>"),
					ftxui::text(" learn_ability <ability>"),
					ftxui::text(" upgrade_ability <ability>"),
					ftxui::text(" kill <pos>"), ftxui::text(" kill_all_npc"),
					ftxui::text(" kill_player"), ftxui::text(" reveal_map"),
					ftxui::text(" hide_map"), ftxui::text(" freeze"),
					ftxui::text(" delay"), ftxui::text(" exit"))),
			ftxui::separatorLight(), ftxui::text(" *pos = A:0, B:10, I:8"),
			ftxui::text(" *ability = aoe_strike, ranged_strike, heal, "
						"teleport"));
	};
	ftxui::Component help = CollapsibleWindow::Create(
		" commands list ", ftxui::Renderer(help_panel), true);
	interactive_elements_[ComponentIndex::kHelpPanel] = help;
	root_->Add(help);
}

void InteractivePanels::CreateCellPanel() {
	auto cell_panel = [this]() {
		const Cell* selected_cell = selected_cell_getter_();
		if (selected_cell == nullptr)
			return ftxui::emptyElement();

		ftxui::Elements lines;

		Coordinate pos = selected_cell->position();
		lines.push_back(
			ftxui::text("position: " + CoordinateParser::ToString(pos)));

		Player* player = world_.player();
		bool is_visible = player->is_visible(pos);

		if (!(is_visible || player->has_explored(pos)))
			return CollapsibleWindow::Padding(ftxui::vbox(lines));

		if (selected_cell->is_impassable())
			lines.push_back(ftxui::text("cell is impassable"));
		else
			lines.push_back(ftxui::text(
				"move cost: " + std::to_string(selected_cell->move_cost())));

		ftxui::Elements statuses_info;
		if (!selected_cell->statuses().empty()) {
			for (StatusType type : selected_cell->statuses())
				statuses_info.push_back(ftxui::text(
					StatusName::Emoji(type) + " " + StatusName::Name(type)));
		}
		ftxui::Elements blocks;
		blocks.push_back(CollapsibleWindow::Padding(ftxui::vbox(lines)));
		if (!statuses_info.empty()) {
			blocks.push_back(ftxui::separatorLight());
			blocks.push_back(
				CollapsibleWindow::Padding(ftxui::vbox(statuses_info)));
		}
		return ftxui::vbox(blocks);
	};

	ftxui::Component cell_render = CollapsibleWindow::Create(
		" cell info ", ftxui::Renderer(cell_panel), true);

	interactive_elements_[ComponentIndex::kCellPanel] = cell_render;
	root_->Add(cell_render);
}
