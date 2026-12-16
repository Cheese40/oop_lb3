#ifndef TYPES_TYPES_H_
#define TYPES_TYPES_H_

#include <cstdlib>
#include <functional>
#include <vector>

class Entity;
class Command;

using ScreenCallback = std::function<void(int)>;
using CommandCallback = std::function<void(const Command&)>;

struct Coordinate {
	int x;
	int y;
	int DistanceTo(const Coordinate& other) const {
		return std::abs(x - other.x) + std::abs(y - other.y);
	}
	bool operator==(const Coordinate& other) const {
		return x == other.x && y == other.y;
	}
	bool operator!=(const Coordinate& other) const { return !(*this == other); }
	Coordinate Shifted(int dx, int dy) const { return {x + dx, y + dy}; }
	std::vector<Coordinate> PathTo(const Coordinate& other) const {
		std::vector<Coordinate> path;

		int x_start = x;
		int y_start = y;
		int x_end = other.x;
		int y_end = other.y;

		int dx_abs = std::abs(x_end - x_start);
		int dy_abs = std::abs(y_end - y_start);

		int step_x = (x_start < x_end) ? 1 : -1;
		int step_y = (y_start < y_end) ? 1 : -1;

		int error = 0;

		int cur_x = x_start;
		int cur_y = y_start;

		while (cur_x != x_end || cur_y != y_end) {
			int error_x = error + dy_abs;
			int error_y = error - dx_abs;

			if (std::abs(error_x) < std::abs(error_y)) {
				error = error_x;
				cur_x += step_x;
			} else {
				error = error_y;
				cur_y += step_y;
			}

			path.push_back({cur_x, cur_y});
		}
		return path;
	}
	std::vector<Coordinate> RingAt(int radius) const {
		std::vector<Coordinate> ring;
		for (int dy = -radius; dy <= radius; ++dy) {
			int dx_abs = radius - std::abs(dy);
			ring.push_back(Shifted(dx_abs, dy));
			if (dx_abs != 0)
				ring.push_back(Shifted(-dx_abs, dy));
		}
		return ring;
	}
};

enum class RobotActionType {
	kRandomMove,
	kMoveToPosition,
	kLearnAbility,
	kUpgradeAbility,
	kUseAbility,
	kPass
};

struct RobotAction {
	RobotActionType type;
	Coordinate target;
};

enum class FactoryAction {
	kSpawn,
	kPass
};

struct ActionResult {
	bool success;
	std::vector<Entity*> killed_entities = {};
};

enum class StatType {
	kEnergy,
	kMovePoints,
	kLevel,
	kExp
};

enum class AbilityType {
	kAoeStrike,
	kRangedStrike,
	kHeal,
	kTeleport,
	kCount
};

enum class StatusType {
	kSlowdown,
	kOverload,
	kBurning,
	kShield,
	kCount
};

#endif