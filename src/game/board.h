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

struct Attack {
	int damage = 0;
	int range = 1;
	Target target = Target::RANDOM;
	bool isSpecial = false;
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

	virtual ptr<Unit> copy() const = 0;
	virtual vu::Vector<Action*> actions() = 0;

	virtual void dealDamage(int damage) = 0;

	virtual bool alive() const = 0;
};

class Board {
public:
	using Coordinate = vu::Vec2<int>;
	using Size = vu::Vec2<int>;
	using Square = std::pair<Terrain, vu::Vector<Unit*>>;
	using Grid = vu::Grid<Square>;

	virtual ~Board() = default;

	virtual void
	addUnit(ptr<Unit> newUnit, Coordinate setupLocation, int team) = 0;

	virtual BoardStatus processTurn() = 0;
	virtual BoardStatus status() = 0;

	virtual const Grid& grid() const = 0;
};

ptr<Board> make_board(Board::Size size,
                      Board::Size setupArea,
                      Board::Coordinate team1Setup,
                      Board::Coordinate team2Setup,
                      Board::Coordinate team1Direction,
                      Board::Coordinate team2Direction);
