#include "board.h"

#include "vu/game/util/RandomEngine.h"
#include "vu/log/Logger.h"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtx/norm.hpp>
#include <limits>
#include <map>
#include <stdexcept>
#include <vu/datatypes/Vector.h>
#include <vu/game/Algorithm.h>

namespace {
constexpr int getTerrainPenalty(TerrainDifficulty difficulty) {
	switch (difficulty) {
	case TerrainDifficulty::DEFAULT: {
		return 0;
	}
	case TerrainDifficulty::DIFFICULT: {
		return 1;
	}
	default: {
		return 100;
	}
	}
}

class BoardImpl : public Board {
public:
	BoardImpl(vug::RandomEngine& re,
	          Size size,
	          Size setupArea,
	          Coordinate team1Setup,
	          Coordinate team2Setup,
	          Coordinate team1Direction,
	          Coordinate team2Direction)
	    : re_(re), grid_(size), size_(size), setupArea_(setupArea),
	      teamSetup_(team1Setup, team2Setup),
	      teamDirection_(team1Direction, team2Direction) {
		for (int y = 0; y < grid_.height(); ++y) {
			for (int x = 0; x < grid_.width(); ++x) {
				grid_.at(x, y) = {Terrain::DEFAULT, {}};
			}
		}
	}

	void addPiece(ptr<Piece> newPiece,
	              Board::Coordinate setupLocation,
	              int team) override {
		assert(setupLocation.x < setupArea_.x);
		assert(setupLocation.y < setupArea_.y);
		Piece* unit = newPiece.get();
		unit->team = team;
		units_.push_back(std::move(newPiece));
		for (Action* action : unit->actions()) {
			uint64_t initiative =
			    uint64_t(re_.randomInt(0, action->initiative + 40));
			actions_.insert({initiative, action});
		}
		unitTeam_[unit] = team;
		Coordinate dirY = teamDirection_[team];
		Coordinate dirX = {dirY.y, -dirY.x};
		auto location =
		    setupLocation.x * dirX + setupLocation.y * dirY + teamSetup_[team];
		grid_.at(location).second.emplace_back(unit);
		unitCoordinates_[unit] = location;
	}

	BoardStatus processTurn() override {
		if (actions_.empty()) {
			return BoardStatus::ERROR;
		}
		auto currentActionIter = actions_.begin();
		Action* currentAction = currentActionIter->second;
		auto nextTime = currentActionIter->first + currentAction->delay;
		actions_.erase(currentActionIter);

		if (currentAction->unit->alive()) {
			switch ((ActionType)currentAction->details.index()) {
			case ActionType::PASS:
				break;
			case ActionType::MOVE:
				nextTime +=
				    processMove(currentAction->unit,
				                std::get<Move>(currentAction->details)) *
				    currentAction->delay;
				break;
			case ActionType::ATTACK:
				nextTime +=
				    processAttack(currentAction->unit,
				                  std::get<Attack>(currentAction->details));
				break;
			}
			actions_.insert({nextTime, currentAction});
		}
		return status();
	}

	BoardStatus status() override {
		int teamPlayerCount[2] = {0, 0};
		for (const auto& pair : unitTeam_) {
			if (pair.first->alive()) {
				++teamPlayerCount[pair.second];
			}
		}
		if (teamPlayerCount[0] * teamPlayerCount[1] > 0) {
			if (actions_.empty()) {
				// No alive players, but no actions to do:
				// game will never finish
				return BoardStatus::ERROR;
			}
			return BoardStatus::ONGOING;
		}
		else {
			return BoardStatus::FINISHED;
		}
	}
	const Grid& grid() const override {
		return grid_;
	}

	int winner() const override {
		int teamPlayerCount[2] = {0, 0};
		for (const auto& pair : unitTeam_) {
			if (pair.first->alive()) {
				++teamPlayerCount[pair.second];
			}
		}
		if (teamPlayerCount[0] > 0 && teamPlayerCount[1] > 0) {
			return -1;
		}
		else if (teamPlayerCount[0] > 0) {
			return 0;
		}
		else if (teamPlayerCount[1] > 0) {
			return 1;
		}
		else {
			return -1;
		}
	}

	void setTerrain(const std::string& terrainMap,
	                const std::map<char, Terrain>& terrainKeys) override {
		int charIdx = 0;
		assert(terrainMap.length() == grid_.size().x * grid_.size().y);
		for (int y = 0; y < grid_.size().y; ++y) {
			for (int x = 0; x < grid_.size().x; ++x) {
				grid_.at(x, y).first = terrainKeys.at(terrainMap[charIdx]);
				charIdx++;
			}
		}
	}

private:
	void collectConnections(vu::Vector<Coordinate>& conn,
	                        const Coordinate& curr,
	                        const Move& move,
	                        bool checkUnits) const {
		static const vu::Vector<Coordinate> shifts = {
		    {0, 1}, {0, -1}, {1, 0}, {-1, 0}};
		for (vu::Vec2i shift : shifts) {
			auto testCoordinate = curr + shift;
			if (!this->grid_.inBounds(testCoordinate)) {
				continue;
			}
			if (move.terrainPenalty[(int)this->grid_.at(testCoordinate)
			                            .first] ==
			    TerrainDifficulty::IMPASSABLE) {
				continue;
			}
			if (checkUnits && !grid_.at(testCoordinate).second.empty()) {
				continue;
			}
			conn.push_back(testCoordinate);
		}
	}

	float friendlyUnitOnWayPenalty(Coordinate coord, Piece* unit) const {
		for (const auto& piece : grid_.at(coord).second) {
			if (unitTeam_.at(piece) == unitTeam_.at(unit) && piece->alive()) {
				// Give some penalty so unit will start looking
				// different route, but not some super long route
				return 8.f;
			}
		}
		return 0.f;
	};

	float distance(const Coordinate& start,
	               const Coordinate& end,
	               const Move& move,
	               Piece* unit) {
		if (start == end) {
			return 0.f;
		}
		float dist = 0.f;
		auto p = move.terrainPenalty[(int)grid_.at(end).first];
		dist += static_cast<int>(getTerrainPenalty(p));
		auto d = glm::abs(end - start);
		dist += d.x + d.y;
		dist += friendlyUnitOnWayPenalty(end, unit);
		return static_cast<float>(dist);
	};

	int processMove(Piece* unit, const Move& move) {
		// Choose where unit attempts to move
		auto startCoordinate = unitCoordinates_.at(unit);
		auto newCoordinate = startCoordinate;
		auto strategy = move.strategy;
		if (move.strategy == MovementStrategy::KEEP_DISTANCE) {
		}

		switch (strategy) {
		case (MovementStrategy::FORWARD): {
			newCoordinate += teamDirection_[unitTeam_[unit]];
			break;
		}
		case (MovementStrategy::STAY): {
			return 0;
			break;
		}
		case (MovementStrategy::KEEP_DISTANCE): {
			// Find longest range attack
			int longestRange = 0;
			for (Action* action : unit->actions()) {
				if (action->details.index() == (int)ActionType::ATTACK) {
					longestRange = std::max(
					    longestRange,
					    std::get<(int)ActionType::ATTACK>(action->details)
					        .range);
				}
			};

			// Find where enemy is farthest, but still valid target
			vu::Vector<Coordinate> coords = {startCoordinate};
			collectConnections(coords, startCoordinate, move, true);
			vu::Vector<int> ranges;
			Coordinate enemiesFarthestCoord = {};
			int enemiesFarthestRange = 0;
			for (int i = 0; i < coords.size(); ++i) {
				auto targets = getPotentialTargets(
				    coords.at(i), unitTeam_[unit], longestRange);
				if (targets.empty()) {
					continue;
				}
				int closestEnemyRange = std::numeric_limits<int>::max();
				for (const target& t : targets) {
					if (closestEnemyRange > t.distance) {
						closestEnemyRange = t.distance;
					}
				}
				if (enemiesFarthestRange < closestEnemyRange) {
					enemiesFarthestRange = closestEnemyRange;
					enemiesFarthestCoord = coords.at(i);
				}
			}
			if (enemiesFarthestRange != 0) {
				newCoordinate = enemiesFarthestCoord;
				break;
			}
			strategy = MovementStrategy::SEARCH;
			LOG_TRACE << "Keep distance changed to search";
			[[fallthrough]];
		}
		case (MovementStrategy::SEARCH): {
			Coordinate start = startCoordinate;
			Coordinate goal = start;
			{
				float dist = std::numeric_limits<float>::infinity();
				for (int i = 0; i < unitCoordinates_.size(); ++i) {
					if (!units_.at(i)->alive()) {
						continue;
					}
					if (unitTeam_.at(unit) ==
					    unitTeam_.at(units_.at(i).get())) {
						continue;
					}
					Coordinate coord = unitCoordinates_.at(units_.at(i).get());
					float d = distance(start, coord, move, unit);
					if (d < dist) {
						dist = d;
						goal = coord;
					}
				}
			}
			vu::Vector<Coordinate> path;
			vu::algo::aStar<Coordinate>(
			    path, start, goal,
			    [&](vu::Vector<Coordinate>& conn, const Coordinate& curr) {
				    this->collectConnections(conn, curr, move, false);
			    },
			    [&](auto coord1, auto coord2) {
				    return distance(coord1, coord2, move, unit);
			    },
			    [&](const vu::Vector<Coordinate>& path) {
				    float total = 0.f;
				    for (int i = 1; i < path.size(); ++i) {
					    total += 1.f;
					    total += getTerrainPenalty(move.terrainPenalty[int(
					        grid_.at(path.at(i)).first)]);
					    total +=
					        this->friendlyUnitOnWayPenalty(path.at(i), unit);
				    }
				    return total;
			    });
			if (path.size() > 1) {
				newCoordinate = path.at(1);
			}
			else {
				LOG_TRACE << "No path found";
			}
			break;
		}
		default: {
			throw std::runtime_error("Movement strategy not implemented");
		}
		}
		TerrainDifficulty newTerrain =
		    move.terrainPenalty[int(grid_.at(newCoordinate).first)];

		// Check if target is free to move to
		if (!grid_.inBounds(newCoordinate)) {
			LOG_TRACE << "Piece tried to move out of bounds: "
			          << startCoordinate << " -> " << newCoordinate;
			return 0; // Nothing to do, trying to move out of bounds
		}
		if (newTerrain == TerrainDifficulty::IMPASSABLE) {
			LOG_TRACE << "Piece tried to move into impassable terrain: "
			          << startCoordinate << " -> " << newCoordinate;
			return 0; // Nothing to do, trying to move where unit cannot
		}
		for (const Piece* unit : grid_.at(newCoordinate).second) {
			if (unit->alive()) {
				LOG_TRACE << "Piece tried to move to occupied location: "
				          << startCoordinate << " -> " << newCoordinate;
				return 0; // Nothing to do, trying to move over another unit
			}
		}

		// Move unit (update look-up coordinate, and change location at grid)
		unitCoordinates_[unit] = newCoordinate;
		grid_.at(startCoordinate).second.removeElements(unit);
		grid_.at(newCoordinate).second.push_back(unit);
		int extraDelay = getTerrainPenalty(newTerrain);
		if (extraDelay > 99) {
			LOG_ERROR << "Unit moved to impassable terrain";
		}
		return extraDelay + move.callback(grid_.at(startCoordinate).first,
		                                  grid_.at(newCoordinate).first);
	}

	struct target {
		Piece* unit;
		int distance;
	};
	vu::Vector<target> getPotentialTargets(Coordinate attackerCoordinate,
	                                       int attackerTeam,
	                                       int range) {
		vu::Vector<target> potentialTargets = {};
		for (auto& pair : unitTeam_) {
			if (pair.second == attackerTeam) {
				continue;
			}
			if (!pair.first->alive()) {
				continue;
			}
			Piece* unit = pair.first;

			auto d = glm::abs(unitCoordinates_.at(unit) - attackerCoordinate);
			int distance = d.x + d.y;
			if (range < distance) {
				continue;
			}
			potentialTargets.emplace_back(unit, distance);
		}
		return potentialTargets;
	}

	int processAttack(Piece* unit, const Attack& attack) {
		auto attackerCoordinate = unitCoordinates_.at(unit);
		auto attackerTeam = unitTeam_.at(unit);

		// Collect potential targets
		vu::Vector<target> potentialTargets =
		    getPotentialTargets(attackerCoordinate, attackerTeam, attack.range);
		if (potentialTargets.empty()) {
			return 0;
		}
		// Choose attack target

		// TODO: Randomize order of targets so that order comes from random
		// engine if multiple valid targets

		target* t = nullptr;
		switch (attack.target) {
		case (Target::RANDOM): {
			t = &potentialTargets.at(0);
		}
		case (Target::CLOSEST): {
			t = std::min_element(potentialTargets.begin(),
			                     potentialTargets.end(),
			                     [](const target& val1, const target& val2) {
				                     return val1.distance < val2.distance;
			                     });
			break;
		}
		case (Target::FARTHEST): {
			t = std::max_element(potentialTargets.begin(),
			                     potentialTargets.end(),
			                     [](const target& val1, const target& val2) {
				                     return val1.distance < val2.distance;
			                     });
			break;
		}
		default:
			throw std::runtime_error(std::string("Argument not handled: ") +
			                         TargetLabels::str(attack.target));
		}

		// Attack unit
		return attack.callback(
		    {.piece = unit, .terrain = grid_.at(attackerCoordinate).first},
		    t->distance,
		    {.piece = t->unit,
		     .terrain = grid_.at(unitCoordinates_[t->unit]).first});
	}

	Grid grid_;
	Size size_;
	Size setupArea_;
	vug::RandomEngine& re_;
	Coordinate teamSetup_[2];
	Coordinate teamDirection_[2];
	vu::Vector<ptr<Piece>> units_;
	std::multimap<uint64_t, Action*> actions_;
	std::map<Piece*, Coordinate> unitCoordinates_;
	std::map<Piece*, int> unitTeam_;
};
} // namespace

ptr<Board> make_board(vug::RandomEngine& re,
                      Board::Size size,
                      Board::Size setupArea,
                      Board::Coordinate team1Setup,
                      Board::Coordinate team2Setup,
                      Board::Coordinate team1Direction,
                      Board::Coordinate team2Direction) {
	return ptr<Board>(new BoardImpl(re, size, setupArea, team1Setup, team2Setup,
	                                team1Direction, team2Direction));
}
