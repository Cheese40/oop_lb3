#ifndef ABILITIES_ABILITY_H_
#define ABILITIES_ABILITY_H_

#include "types/types.h"

class Robot;
class GameGrid;
class Cell;

class Ability {
public:
	virtual ~Ability() = default;

	virtual ActionResult Use(Robot& user, Coordinate target, GameGrid& grid,
							 ScreenCallback refresh_ui) const = 0;

	virtual bool CanUseOn(const Robot& user, const Cell& cell) const = 0;

	virtual AbilityType type() const = 0;
	virtual int energy_cost() const = 0;
	virtual int range() const = 0;
};

#endif