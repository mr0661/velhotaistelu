#pragma once
#include "../datatypes/ptr.h"
#include "vu/datatypes/Vec.h"
#include "vu/datatypes/Vector.h"

#include <variant>
#include <vu/datatypes/EnumStringMapping.h>
#include <vu/datatypes/Grid.h>

VU_MAKE_ENUM(MovementStrategy, STAY, FORWARD, RANDOM, SEARCH, KEEP_DISTANCE);
VU_MAKE_ENUM(Target, RANDOM, CLOSEST, FARTHEST);
VU_MAKE_ENUM(ActionType, PASS, MOVE, ATTACK);
VU_MAKE_ENUM(Terrain, DEFAULT = 0, FOREST, HILL, MOUNTAIN, SIZE);
VU_MAKE_ENUM(BoardStatus, FINISHED = 0, ONGOING, ERROR);

class Unit;

struct Pass {};
struct Move {
	MovementStrategy strategy = MovementStrategy::STAY;
	int terrainPenalty[int(Terrain::SIZE)] = {};
};

using AttackCallback = std::function<int(Unit*)>;
struct Attack {
	AttackCallback callback;
	int range = 1;
	Target target = Target::RANDOM;
};

using ActionTypeVariant = std::variant<Pass, Move, Attack>;

struct Action {
	int initiative;
	int delay;
	Unit* unit;
	ActionTypeVariant details;
};

class Unit {
public:
	virtual ~Unit() = default;

	/** Copy unit */
	virtual ptr<Unit> copy() const = 0;

	/** List actions unit has */
	virtual vu::Vector<Action*> actions() = 0;

	/** Show if unit is alive or dead (dead cannot take actions) */
	virtual bool alive() const = 0;
};

class Board {
public:
	using Coordinate = vu::Vec2<int>;
	using Size = vu::Vec2<int>;
	using Square = std::pair<Terrain, vu::Vector<Unit*>>;
	using Grid = vu::Grid<Square>;

	virtual ~Board() = default;

	/** Add new unit to board, typically during the setup */
	virtual void
	addUnit(ptr<Unit> newUnit, Coordinate setupLocation, int team) = 0;

	/** Process single action, and return current status of the game after the action */
	virtual BoardStatus processTurn() = 0;

	/** Current status of the game */
	virtual BoardStatus status() = 0;

	/** Game grid */
	virtual const Grid& grid() const = 0;
};

/** Make standard board */
ptr<Board> make_board(Board::Size size,
                      Board::Size setupArea,
                      Board::Coordinate team1Setup,
                      Board::Coordinate team2Setup,
                      Board::Coordinate team1Direction,
                      Board::Coordinate team2Direction);
