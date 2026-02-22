#include "board.h"

#include "datatypes.h"
#include "vu/log/Logger.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <vu/game/Algorithm.h>
#include <vu/game/util/RandomEngine.h>

namespace {
class BoardImpl : public Board {
public:
	~BoardImpl() override;

	BoardImpl(vug::RandomEngine& re,
	          const Size& size,
	          const std::string& terrain,
	          const TerrainMappings& map);

	void addPiece(Piece p) final;

	vu::Vector<Id> findPieces(FindCriteria cr) const final;

	vu::Vector<Coordinate> findRoute(Coordinate from,
	                                 Coordinate to,
	                                 const TerrainPenalty& terrainPenalty,
	                                 const TeamPenalty& piecePenalty,
	                                 Distance maxLength) const final;

	vu::Vector<Coordinate> giveNeighbours(Coordinate point,
	                                      const TerrainPenalty& tp) const;

	void move(Id piece, Coordinate location) final;

	void turn(Id piece, Team newTeam) final;

	Terrain terrain(Coordinate location) const final;

	const vu::Vector<Id>& pieces(Coordinate location) const final;

	const vu::Grid<vu::Vector<Id>>& pieceGrid() const final;

	const vu::Grid<Terrain>& terrainGrid() const final;

private:
	bool aStar(vu::Vector<Coordinate> route,
	           Coordinate start,
	           Coordinate end,
	           const TerrainPenalty& terrainPenalty,
	           const TeamPenalty& teamPenalty,
	           Distance maxDistance) const;

	vug::RandomEngine& re_;
	vu::Grid<Terrain> terrain_;
	vu::Grid<vu::Vector<Id>> pieceGrid_;
	vu::Vector<Piece> allPieces_;
};

BoardImpl::~BoardImpl() {
}

BoardImpl::BoardImpl(vug::RandomEngine& re,
                     const Size& size,
                     const std::string& terrain,
                     const Board::TerrainMappings& map)
    : re_(re), terrain_(size), pieceGrid_(size), allPieces_() {
	std::map<char, Terrain> tmap;
	if (terrain.size() != size.x * size.y) {
		throw std::range_error("Size mismatch");
	}
	for (Terrain i = Terrain(0); i < Terrain::SIZE; i = Terrain(int(i) + 1)) {
		tmap[map.at(i)] = i;
	}
	int idx = 0;
	for (int y = 0; y < size.y; ++y) {
		for (int x = 0; x < size.x; ++x) {
			terrain_.at(x, y) = tmap.at(terrain.at(idx));
			++idx;
		}
	}
}

void BoardImpl::addPiece(Piece p) {
	if (allPieces_.size() <= p.id) {
		allPieces_.resize(p.id + 1);
	}
	allPieces_.at(p.id) = p;
	pieceGrid_.at(p.location).push_back(p.id);
}

vu::Vector<Id> BoardImpl::findPieces(FindCriteria cr) const {
	vu::Vector<Id> p;
	std::map<Id, Distance> dists;
	for (const Piece& piece : allPieces_) {
		vu::Vector<Coordinate> route;
		bool pathFound =
		    aStar(route, cr.searchStart, piece.location, *cr.terrainPenalty,
		          *cr.teamPenalty, cr.maxDistance);
		if (!pathFound) {
			continue;
		}

		Distance dist = 0;
		for (int i = 1; i < route.size(); ++i) {
			dist += (*cr.terrainPenalty)[terrain_.at(route.at(i))];
			for (const Id id : pieceGrid_.at(route.at(i))) {
				dist += (*cr.teamPenalty)[allPieces_[id].team];
			}
		}
		if (cr.valid && !cr.valid(piece, dist)) {
			continue;
		}

		p.push_back(piece.id);
		dists[piece.id] = dist;
	}
	if (cr.lt) {
		auto lt = [&](const Id& l, const Id& r) {
			return cr.lt(allPieces_[l], dists[l], allPieces_[r], dists[r]);
		};
		std::sort(p.begin(), p.end(), lt);
	}
	else {
		p.shuffle(re_);
	}
	return p;
}

vu::Vector<Coordinate>
BoardImpl::findRoute(Coordinate from,
                     Coordinate to,
                     const TerrainPenalty& terrainPenalty,
                     const TeamPenalty& piecePenalty,
                     Distance maxLength) const {
	vu::Vector<Coordinate> route;
	bool pathFound =
	    aStar(route, from, to, terrainPenalty, piecePenalty, maxLength);
	return pathFound ? route : vu::Vector<Coordinate>{};
}

void BoardImpl::move(Id piece, Coordinate location) {
	pieceGrid_.at(allPieces_[piece].location).removeElements(piece);
	allPieces_[piece].location = location;
	pieceGrid_.at(location).push_back(piece);
}

void BoardImpl::turn(Id piece, Team team) {
	allPieces_[piece].team = team;
}

vu::Vector<Coordinate>
BoardImpl::giveNeighbours(Coordinate point, const TerrainPenalty& tp) const {
	static constexpr vu::Array<Coordinate, 4> shifts = {
	    {0, 1}, {0, -1}, {1, 0}, {-1, 0}};
	vu::Vector<Coordinate> neighbours;

	for (vu::Vec2i shift : shifts) {
		auto testCoordinate = point + shift;
		if (!this->terrain_.inBounds(testCoordinate)) {
			continue;
		}
		if (tp[this->terrain_.at(testCoordinate)] < 0) {
			continue;
		}
		neighbours.emplace_back(testCoordinate);
	}
	return neighbours;
}

Terrain BoardImpl::terrain(Coordinate location) const {
	return terrain_.at(location);
}

const vu::Vector<Id>& BoardImpl::pieces(Coordinate location) const {
	return pieceGrid_.at(location);
}

const vu::Grid<vu::Vector<Id>>& BoardImpl::pieceGrid() const {
	return pieceGrid_;
}

const vu::Grid<Terrain>& BoardImpl::terrainGrid() const {
	return terrain_;
}
bool BoardImpl::aStar(vu::Vector<Coordinate> route,
                      Coordinate start,
                      Coordinate end,
                      const TerrainPenalty& terrainPenalty,
                      const TeamPenalty& teamPenalty,
                      Distance maxDistance) const {
	const auto collectConnections = [&](vu::Vector<Coordinate>& conn,
	                                    const Coordinate& curr) {
		conn = this->giveNeighbours(curr, terrainPenalty);
	};
	const auto distance = [&](Coordinate start, Coordinate end) {
		auto d = glm::abs(start - end);
		float dist = d.x + d.y - 1 + terrainPenalty[terrain_.at(end)];
		return dist;
	};
	const auto pathLength = [&](const vu::Vector<Coordinate>& path) {
		int total = 0;
		for (int i = 1; i < path.size(); ++i) {
			total += terrainPenalty[terrain_.at(path.at(i))];
			for (const Id id : pieceGrid_.at(path.at(i))) {
				total += teamPenalty[allPieces_[id].team];
			}
		}
		return (float)total;
	};
	return vu::algo::aStar(route, start, end, collectConnections, distance,
	                       pathLength, maxDistance);
}
} // namespace

ptr<Board> Board::make(vug::RandomEngine& re,
                       const Size& size,
                       const std::string& terrain,
                       const Board::TerrainMappings& map) {
	return ptr<Board>(new BoardImpl(re, size, terrain, map));
}
