#ifndef GAME_GRID_GAME_GRID_H_
#define GAME_GRID_GAME_GRID_H_

#include <vector>

#include "cell.h"
#include "level/stage_config.h"
#include "types/random.h"
#include "types/types.h"

class Entity;

class GameGrid {
private:
	inline static const Cell kEmptyCell = Cell();

	Random& random_;
	int width_ = 1;
	int height_ = 1;
	std::vector<std::vector<Cell>> grid_;

public:
	explicit GameGrid(Random& random);

	void Reset(int width, int height, bool default_passable,
			   int default_move_cost, const std::vector<CellConfig>& cells);

	void UpdateCellStatuses(Coordinate center);

	void Place(Entity* entity);
	void Remove(Entity* entity);

	void set_passability(Coordinate pos, bool state);

	bool is_pos_available(Coordinate pos) const;
	bool is_area_available(Coordinate pos, int width, int height) const;
	bool is_pos_valid(Coordinate pos) const;
	bool is_area_valid(Coordinate pos, int width, int height) const;

	const Cell& cell(Coordinate pos) const;
	Cell& cell_mutable(Coordinate pos);

	Entity* entity(Coordinate pos) const { return cell(pos).entity(); }

	int height() const { return height_; }
	int width() const { return width_; }
};

#endif
