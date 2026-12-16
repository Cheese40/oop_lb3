#ifndef ENTITIES_PLAYER_H_
#define ENTITIES_PLAYER_H_

#include <vector>

#include "robot.h"
#include "types/types.h"

class Cell;

class Player : public Robot {
protected:
	int grid_width_;
	int grid_height_;
	bool is_map_hidden_ = true;
	std::vector<std::vector<bool>> explored_map_;
	void UpdateExploredMap();

public:
	Player(int start_level, Coordinate pos, int grid_width, int grid_height);
	ActionResult Move(int dx, int dy, const Cell& target_cell) override;

	void SetPosition(Coordinate pos) override;
	void ResetExploration(Coordinate pos, int grid_width, int grid_height);

	bool has_explored(Coordinate pos) const;
	bool RestoreExploration(const std::vector<std::vector<bool>>& explored,
							bool hidden);
	bool is_visible(Coordinate pos) const {
		return !is_map_hidden_ || can_see(pos);
	}

	void Accept(EntityVisitor& visitor) override { visitor.Visit(*this); }
	void Accept(ConstEntityVisitor& visitor) const override {
		visitor.Visit(*this);
	}

	bool is_map_hidden() const { return is_map_hidden_; }
	void RevealMap() { is_map_hidden_ = false; }
	void HideMap() { is_map_hidden_ = true; }
};
#endif