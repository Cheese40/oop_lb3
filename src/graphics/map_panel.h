#ifndef GRAPHICS_MAP_PANEL_H_
#define GRAPHICS_MAP_PANEL_H_

#include <functional>
#include <string>
#include <vector>
#include <utility>

#include <ftxui/screen/color.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

class World;
class GameGrid;
class Cell;
class Player;
struct Coordinate;
enum class AbilityType;

class MapPanel {
private:
	class EntityRenderVisitor;

	enum class RenderMode {
		kNormal,
		kEnemies,
		kPassability,
		kStatuses,
		kCount
	};

	static constexpr int kCellWidth = 6;

	const World& world_;
	int active_row_index_ = 0;
	int active_column_index_ = 0;
	std::vector<std::vector<ftxui::Component>> map_buttons_;
	std::function<void(const Cell*)> select_callback_;
	std::function<AbilityType()> selected_ability_getter_;

	std::vector<std::string> render_mode_names_;
	int render_mode_index_ = 0;
	ftxui::Component render_mode_selector_;

	ftxui::Component root_;
	ftxui::Component map_container_;

	int viewport_width_ = 1;
	int viewport_height_ = 1;

	const GameGrid& grid() const;
	const Player* player() const;

	RenderMode render_mode() const {
		return static_cast<RenderMode>(render_mode_index_);
	}
	std::string FormatMoveCost(int move_cost, bool is_impassable) const;

	void CreateRenderModeSelector();
	void CreateMapButtons();
	ftxui::Component CreateMapButton(int x, int y);

	ftxui::Color ColorForAbility(AbilityType type) const;
	ftxui::Color MoveCostColor(int move_cost) const;
	ftxui::Decorator CellColor(const Cell& target_cell) const;
	ftxui::Decorator EnemyColor(const Cell& target_cell) const;
	ftxui::Decorator PassabilityColor(const Cell& target_cell) const;
	ftxui::Decorator StatusColor(const Cell& target_cell) const;
	ftxui::Element RenderVisibleCellCore(const Cell& target_cell) const;
	ftxui::Element RenderCell(const Cell& grid_cell, bool is_right_edge,
							  bool is_bottom_edge) const;
	ftxui::Element RenderMapTopBorder(int start_x) const;
	ftxui::Element RenderMapLeftBorder(int start_y) const;

	Coordinate CameraTopLeft() const;

public:
	explicit MapPanel(const World& world);

	void Rebuild();

	void set_selected_ability_callback(std::function<AbilityType()> callback) {
		selected_ability_getter_ = std::move(callback);
	}
	void set_select_callback(std::function<void(const Cell*)> select_callback) {
		select_callback_ = std::move(select_callback);
	}
	const ftxui::Component& root_component() const { return root_; }
	ftxui::Element panel() const;
};

#endif