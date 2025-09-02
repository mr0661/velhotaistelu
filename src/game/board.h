#pragma once
#include "../datatypes/ptr.h"

#include <map>
#include <variant>
#include <vu/datatypes/EnumStringMapping.h>
#include <vu/datatypes/Grid.h>
#include <vu/datatypes/Vec.h>
#include <vu/datatypes/Vector.h>
#include <vu/game/util/RandomEngine.h>

VU_MAKE_ENUM(MovementStrategy, STAY, FORWARD, RANDOM, SEARCH, KEEP_DISTANCE);
VU_MAKE_ENUM(Target, RANDOM, CLOSEST, FARTHEST);
VU_MAKE_ENUM(ActionType, PASS, MOVE, ATTACK);
VU_MAKE_ENUM(Terrain, DEFAULT = 0, FOREST, HILL, MOUNTAIN, SIZE);
VU_MAKE_ENUM(TerrainDifficulty, DEFAULT = 0, DIFFICULT, IMPASSABLE, SIZE);
VU_MAKE_ENUM(BoardStatus, FINISHED = 0, ONGOING, ERROR);

class Piece;

struct Pass {};

using MoveCallback = std::function<int(Terrain /*Start*/, Terrain /*End*/)>;
struct Move {
	MoveCallback callback;
	MovementStrategy strategy = MovementStrategy::STAY;
	TerrainDifficulty terrainPenalty[int(Terrain::SIZE)] = {};
};

using AttackDistance = int;
struct PieceInfo {
	Piece* piece;
	Terrain terrain;
};
using AttackCallback = std::function<int(
    PieceInfo /*Attacker*/, AttackDistance, PieceInfo /*Target*/)>;
struct Attack {
	AttackCallback callback;
	int range = 1;
	Target target = Target::RANDOM;
};

using ActionTypeVariant = std::variant<Pass, Move, Attack>;

struct Action {
	int initiative;
	int delay;
	Piece* unit;
	ActionTypeVariant details;
};

class Piece {
public:
	virtual ~Piece() = default;

	/** Copy unit */
	virtual ptr<Piece> copy() const = 0;

	/** List actions unit has */
	virtual vu::Vector<Action*> actions() = 0;

	/** Show if unit is alive or dead (dead cannot take actions) */
	virtual bool alive() const = 0;

	int team = 0;
};

class Board {
public:
	using Coordinate = vu::Vec2<int>;
	using Size = vu::Vec2<int>;
	using Square = std::pair<Terrain, vu::Vector<Piece*>>;
	using Grid = vu::Grid<Square>;

	virtual ~Board() = default;

	/** Add new unit to board, typically during the setup */
	virtual void
	addPiece(ptr<Piece> newPiece, Coordinate setupLocation, int team) = 0;

	/** Process single action, and return current status of the game */
	virtual BoardStatus processTurn() = 0;

	/** Current status of the game */
	virtual BoardStatus status() = 0;

	/** Current status of the game */
	virtual int winner() const = 0;

	/** Game grid */
	virtual const Grid& grid() const = 0;

	virtual void setTerrain(const std::string& terrainMap,
	                        const std::map<char, Terrain>& terrainKeys) = 0;
};

/** Make standard board */
ptr<Board> make_board(vug::RandomEngine& re,
                      Board::Size size,
                      Board::Size setupArea,
                      Board::Coordinate team1Setup,
                      Board::Coordinate team2Setup,
                      Board::Coordinate team1Direction,
                      Board::Coordinate team2Direction);
