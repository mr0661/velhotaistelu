#pragma once
#include "datatypes.h"
#include "vu/datatypes/Grid.h"

#include <functional>
#include <limits>
#include <vu/datatypes/Array.h>
#include <vu/datatypes/Vector.h>
#include <vu/game/util/RandomEngine.h>

namespace {
const TerrainPenalty defaultTerrainPenalty{1, 1, 1, 1, 1};
const TeamPenalty defaultTeamPenalty = {0, 0};
} // namespace

struct Piece {
	Id id;
	Coordinate location;
	Team team;
};

struct FindCriteria {
	Coordinate searchStart;
	Distance maxDistance = std::numeric_limits<Distance>::max();
	std::function<bool(Piece /*candidate*/, Distance)> valid;
	std::function<bool(Piece, Distance, Piece, Distance)> lt;
	const TerrainPenalty* terrainPenalty = &defaultTerrainPenalty;
	const TeamPenalty* teamPenalty = &defaultTeamPenalty;
};

class Board {
public:
	using TerrainMappings = vu::Array<char, Terrain::SIZE>;
	virtual ~Board() = default;
	static ptr<Board> make(vug::RandomEngine& re,
	                       const Size& size,
	                       const std::string& terrain,
	                       const TerrainMappings& map);

	virtual void addPiece(Piece p) = 0;

	virtual vu::Vector<Id> findPieces(FindCriteria cr) const = 0;

	virtual vu::Vector<Coordinate>
	findRoute(Coordinate from,
	          Coordinate to,
	          const TerrainPenalty& terrainPenalty,
	          const TeamPenalty& piecePenalty,
	          Distance maxLength) const = 0;

	virtual void move(Id piece, Coordinate location) = 0;

	virtual void turn(Id piece, Team newTeam) = 0;

	virtual Terrain terrain(Coordinate location) const = 0;

	virtual const vu::Vector<Id>& pieces(Coordinate location) const = 0;

	virtual const vu::Grid<vu::Vector<Id>>& pieceGrid() const = 0;

	virtual const vu::Grid<Terrain>& terrainGrid() const = 0;
};
