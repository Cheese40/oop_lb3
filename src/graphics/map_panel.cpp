#include "map_panel.h"

#include <algorithm>

#include <ftxui/component/component_options.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>

#include "abilities/ability.h"
#include "entities/entity.h"
#include "entities/robot.h"
#include "entities/player.h"
#include "entities/factory.h"
#include "entities/const_entity_visitor.h"
#include "world/world.h"
#include "game_grid/game_grid.h"
#include "game_grid/cell.h"
#include "game_grid/game_grid_config.h"
#include "parser/coordinate_parser.h"
#include "types/types.h"
#include "status_name.h"
#include "color_config.h"
#include "map_panel_config.h"

class MapPanel::EntityRenderVisitor : public ConstEntityVisitor {
private:
	Coordinate cell_pos_;
	ftxui::Element result_ = ftxui::emptyElement();

	std::string StatusPrefix(const Robot& robot) const {
		const auto& statuses = robot.statuses().all();
		if (statuses.empty())
			return "";
		return StatusName::Emoji(statuses.front()->type());
	}

public:
	explicit EntityRenderVisitor(Coordinate cell_pos) : cell_pos_(cell_pos) {}

	void Visit(const Player& player) override {
		result_ = ftxui::vbox(ftxui::text(StatusPrefix(player) + "🤖👤"),
							  ftxui::text(std::to_string(player.hp()) + "♥"));
	}

	void Visit(const Robot& robot) override {
		result_ =
			ftxui::vbox(ftxui::text(StatusPrefix(robot) + std::string("🤖") +
									(robot.is_enemy() ? "🔴" : "🟢")),
						ftxui::text(std::to_string(robot.hp()) + "♥"));
	}

	void Visit(const Factory& factory) override {
		if (factory.position() != cell_pos_) {
			result_ = ftxui::vbox(ftxui::text("🏭"), ftxui::text(""));
			return;
		}
		result_ = ftxui::vbox(ftxui::text(std::string("🏭 ") +
										  (factory.is_enemy() ? "🔴" : "🟢")),
							  ftxui::text(std::to_string(factory.hp()) + "♥"));
	}

	ftxui::Element result() const { return result_; }
};

MapPanel::MapPanel(const World& world)
	: world_(world),
	  render_mode_names_({"Normal", "Enemies", "Passability", "Statuses"}),
	  root_(ftxui::Container::Vertical({})),
	  map_container_(ftxui::Container::Vertical({}, &active_row_index_)) {
	CreateRenderModeSelector();
	root_->Add(map_container_);
	Rebuild();
}

const GameGrid& MapPanel::grid() const {
	return world_.grid();
}

const Player* MapPanel::player() const {
	return world_.player();
}

void MapPanel::Rebuild() {
	viewport_width_ =
		std::min(grid().width(), map_panel_config::kMaxViewportWidth);
	viewport_height_ =
		std::min(grid().height(), map_panel_config::kMaxViewportHeight);
	viewport_width_ = std::max(viewport_width_, 1);
	viewport_height_ = std::max(viewport_height_, 1);
	active_row_index_ = 0;
	active_column_index_ = 0;
	CreateMapButtons();
}

void MapPanel::CreateRenderModeSelector() {
	ftxui::MenuOption option = ftxui::MenuOption::Horizontal();
	option.entries = &render_mode_names_;
	option.selected = &render_mode_index_;
	option.entries_option.transform = [](const ftxui::EntryState& state) {
		ftxui::Element e = ftxui::text(state.label);
		if (state.active)
			e |= ftxui::color(color_config::kSelected);
		else
			e |= ftxui::color(color_config::kAvailable);
		return e;
	};
	auto ignore_hover = [](ftxui::Event event) {
		if (!event.is_mouse())
			return false;
		return event.mouse().motion == ftxui::Mouse::Motion::Moved;
	};

	render_mode_selector_ =
		ftxui::CatchEvent(ftxui::Menu(option), ignore_hover);
	root_->Add(render_mode_selector_);
}

std::string MapPanel::FormatMoveCost(int move_cost, bool is_impassable) const {
	if (is_impassable || move_cost > 99)
		return "><";
	return ((move_cost < 10) ? "0" : "") + std::to_string(move_cost);
}

ftxui::Element MapPanel::RenderVisibleCellCore(const Cell& target_cell) const {
	Entity* entity = target_cell.entity();
	if (entity != nullptr) {
		EntityRenderVisitor visitor(target_cell.position());
		entity->Accept(visitor);
		return visitor.result();
	}

	std::string emojis_line_1;
	std::string emojis_line_2;
	int i = 0;
	for (StatusType type : target_cell.statuses()) {
		if (i % 2 == 0)
			emojis_line_1 += StatusName::Emoji(type);
		else
			emojis_line_2 += StatusName::Emoji(type);
		++i;
	}

	return ftxui::vbox(ftxui::text(emojis_line_1), ftxui::text(emojis_line_2));
}

ftxui::Color MapPanel::ColorForAbility(AbilityType type) const {
	switch (type) {
		case AbilityType::kAoeStrike:
			return color_config::kAbilityAoeStrike;
		case AbilityType::kRangedStrike:
			return color_config::kAbilityRangedStrike;
		case AbilityType::kHeal:
			return color_config::kAbilityHeal;
		case AbilityType::kTeleport:
			return color_config::kAbilityTeleport;
		case AbilityType::kCount:
			return color_config::kTerminalBackground;
	}
	return ftxui::Color::Default;
}

ftxui::Color MapPanel::MoveCostColor(int move_cost) const {
	int min_cost = game_grid_config::kMinMoveCost;
	int max_cost = game_grid_config::kMaxMoveCost;
	if (max_cost <= min_cost)
		return color_config::kPositive;

	float t = static_cast<float>(move_cost - min_cost) / (max_cost - min_cost);
	t = std::clamp(t, 0.0f, 1.0f);

	return ftxui::Color::Interpolate(t, color_config::kPositive,
									 color_config::kNegative);
}

ftxui::Decorator MapPanel::CellColor(const Cell& target_cell) const {
	Coordinate cell_pos = target_cell.position();

	AbilityType active_ability_type = target_cell.active_ability();
	if (active_ability_type != AbilityType::kCount &&
		player()->is_visible(cell_pos))
		return ftxui::bgcolor(ColorForAbility(active_ability_type));

	ftxui::Decorator mode_color = ftxui::nothing;

	switch (render_mode()) {
		case RenderMode::kNormal:
			break;
		case RenderMode::kEnemies:
			mode_color = EnemyColor(target_cell);
			break;
		case RenderMode::kPassability:
			mode_color = PassabilityColor(target_cell);
			break;
		case RenderMode::kStatuses:
			mode_color = StatusColor(target_cell);
			break;
		case RenderMode::kCount:
			break;
	}

	if (target_cell.is_impassable() &&
		(player()->is_visible(cell_pos) || player()->has_explored(cell_pos)))
		return mode_color | ftxui::bgcolor(color_config::kMapImpassable);

	if (!selected_ability_getter_)
		return mode_color;

	AbilityType selected_ability_type = selected_ability_getter_();
	const Ability* selected_ability =
		player()->abilities().get(selected_ability_type);
	if (selected_ability == nullptr ||
		player()->position().DistanceTo(cell_pos) > selected_ability->range())
		return mode_color;

	if (selected_ability->CanUseOn(*player(), target_cell))
		return ftxui::bgcolor(color_config::kMapAbilityCanUse);

	return ftxui::bgcolor(color_config::kMapAbilityInRange);
}

ftxui::Decorator MapPanel::EnemyColor(const Cell& target_cell) const {
	if (!player()->is_visible(target_cell.position()))
		return ftxui::nothing;

	Entity* entity = target_cell.entity();
	if (entity == nullptr || !entity->is_alive())
		return ftxui::nothing;

	return entity->is_enemy() ? ftxui::bgcolor(color_config::kNegative)
							  : ftxui::bgcolor(color_config::kPositive);
}

ftxui::Decorator MapPanel::PassabilityColor(const Cell& target_cell) const {
	Coordinate cell_pos = target_cell.position();
	if (!player()->is_visible(cell_pos) && !player()->has_explored(cell_pos))
		return ftxui::nothing;

	if (target_cell.is_impassable())
		return ftxui::bgcolor(color_config::kMapImpassableGray);

	return ftxui::bgcolor(MoveCostColor(target_cell.move_cost()));
}

ftxui::Decorator MapPanel::StatusColor(const Cell& target_cell) const {
	Coordinate cell_pos = target_cell.position();
	if (!player()->is_visible(cell_pos))
		return ftxui::nothing;

	if (!target_cell.has_statuses())
		return ftxui::nothing;

	for (StatusType type : target_cell.statuses())
		if (StatusName::IsNegative(type))
			return ftxui::bgcolor(color_config::kNegative);

	return ftxui::bgcolor(color_config::kPositive);
}

ftxui::Element MapPanel::RenderCell(const Cell& target_cell, bool is_right_edge,
									bool is_bottom_edge) const {
	ftxui::Element core;
	Coordinate cell_pos = target_cell.position();
	std::string move_cost =
		FormatMoveCost(target_cell.move_cost(), target_cell.is_impassable());
	std::string down_border = "─ " + move_cost + " ─";
	if (!player()->is_visible(cell_pos)) {
		core = ftxui::vbox(ftxui::text(" ? ? ?"), ftxui::text("? ? ? "));
		if (!player()->has_explored(cell_pos))
			down_border = "─? ? ─";
	} else
		core = RenderVisibleCellCore(target_cell);

	core |= ftxui::hcenter;
	core |= ftxui::size(ftxui::WIDTH, ftxui::EQUAL, kCellWidth);
	core |= CellColor(target_cell);

	std::string right_down_corner = is_bottom_edge	? is_right_edge ? "╯" : "┴"
									: is_right_edge ? "┤"
													: "┼";

	ftxui::Element right_border = ftxui::vtext("││" + right_down_corner);

	return ftxui::hbox(ftxui::vbox(core, ftxui::text(down_border)),
					   right_border);
}

ftxui::Element MapPanel::RenderMapTopBorder(int start_x) const {
	ftxui::Elements top_border;
	int end_x = start_x + viewport_width_;
	for (int x = start_x; x < end_x; x++) {
		std::string corner = (x == (end_x - 1)) ? "╮" : "┬";
		top_border.push_back(ftxui::vbox(
			ftxui::text(CoordinateParser::IntToLetters(x)) | ftxui::center,
			ftxui::text("──────" + corner)));
	}
	return ftxui::hbox(top_border);
}

ftxui::Element MapPanel::RenderMapLeftBorder(int start_y) const {
	ftxui::Elements left_border;
	int end_y = start_y + viewport_height_;
	left_border.push_back(ftxui::text(""));
	left_border.push_back(ftxui::text("╭") | ftxui::align_right);
	for (int y = start_y; y < end_y; y++) {
		std::string corner = y == end_y - 1 ? "╰" : "├";
		left_border.push_back(ftxui::hbox(
			ftxui::text(CoordinateParser::IntToDigits(y)) | ftxui::center |
				ftxui::size(ftxui::WIDTH, ftxui::Constraint::EQUAL, 3),
			ftxui::vtext("││" + corner)));
	}

	return ftxui::vbox(left_border);
}

Coordinate MapPanel::CameraTopLeft() const {
	int max_camera_x = std::max(0, grid().width() - viewport_width_);
	int max_camera_y = std::max(0, grid().height() - viewport_height_);
	int camera_x = std::clamp(player()->position().x - viewport_width_ / 2, 0,
							  max_camera_x);
	int camera_y = std::clamp(player()->position().y - viewport_height_ / 2, 0,
							  max_camera_y);
	return {camera_x, camera_y};
}

ftxui::Element MapPanel::panel() const {
	Coordinate camera = CameraTopLeft();

	ftxui::Elements rows;
	rows.push_back(RenderMapTopBorder(camera.x));
	for (int y = 0; y < viewport_height_; ++y) {
		ftxui::Elements row;
		for (int x = 0; x < viewport_width_; ++x)
			row.push_back(map_buttons_[y][x]->Render());
		rows.push_back(ftxui::hbox(row));
	}

	ftxui::Element map =
		ftxui::hbox({RenderMapLeftBorder(camera.y), ftxui::vbox(rows)});

	return window(ftxui::text(" Map "),
				  ftxui::vbox(map | ftxui::frame, ftxui::separatorLight(),
							  render_mode_selector_->Render() | ftxui::center));
}

ftxui::Component MapPanel::CreateMapButton(int x, int y) {
	ftxui::ButtonOption option;
	option.transform = [this, x, y](const ftxui::EntryState&) {
		Coordinate camera = CameraTopLeft();
		return RenderCell(grid().cell({camera.x + x, camera.y + y}),
						  x == viewport_width_ - 1, y == viewport_height_ - 1);
	};

	ftxui::Component button = ftxui::Button(
		"",
		[this, x, y] {
			if (select_callback_) {
				Coordinate camera = CameraTopLeft();
				select_callback_(&grid().cell({camera.x + x, camera.y + y}));
			}
		},
		option);
	return button;
}

void MapPanel::CreateMapButtons() {
	map_container_->DetachAllChildren();
	map_buttons_.clear();
	map_buttons_.resize(viewport_height_);

	for (int y = 0; y < viewport_height_; y++) {
		for (int x = 0; x < viewport_width_; x++)
			map_buttons_[y].push_back(CreateMapButton(x, y));
		map_container_->Add(ftxui::Container::Horizontal(
			map_buttons_[y], &active_column_index_));
	}
}
