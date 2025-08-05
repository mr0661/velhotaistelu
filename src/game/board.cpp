#include "board.h"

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
	BoardImpl(Size size,
	          Size setupArea,
	          Coordinate team1Setup,
	          Coordinate team2Setup,
	          Coordinate team1Direction,
	          Coordinate team2Direction)
	    : grid_(size), size_(size), setupArea_(setupArea),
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
		units_.push_back(std::move(newPiece));
		for (Action* action : unit->actions()) {
			actions_.insert({uint64_t(action->initiative), action});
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
			return BoardStatus::ONGOING;
		}
		else {
			return BoardStatus::FINISHED;
		}
	}

	const Grid& grid() const override {
		return grid_;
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
	int processMove(Piece* unit, const Move& move) {
		// Choose where unit attempts to move
		auto startCoordinate = unitCoordinates_.at(unit);
		auto newCoordinate = startCoordinate;
		switch (move.strategy) {
		case (MovementStrategy::FORWARD): {
			LOG_TRACE << teamDirection_[unitTeam_[unit]];
			newCoordinate += teamDirection_[unitTeam_[unit]];
			break;
		}
		case (MovementStrategy::STAY): {
			return 0;
			break;
		}
		case (MovementStrategy::SEARCH): {
			auto friendlyUnitOnWayPenalty = [&](Coordinate coord) {
				for (const auto& piece : grid_.at(coord).second) {
					if (unitTeam_[piece] == unitTeam_[unit] && piece->alive()) {
						// Give some penalty so unit will start looking
						// different route, but not some super long route
						return 8.f;
					}
				}
				return 0.f;
			};
			auto distance = [&](const Coordinate& start,
			                    const Coordinate& end) {
				if (start == end) {
					return 0.f;
				}
				float dist = 0.f;
				auto p = move.terrainPenalty[(int)grid_.at(end).first];
				dist += static_cast<int>(getTerrainPenalty(p));
				auto d = glm::abs(end - start);
				dist += d.x + d.y;
				dist += friendlyUnitOnWayPenalty(end);
				return static_cast<float>(dist);
			};
			auto pathLength = [&](const vu::Vector<Coordinate>& path) {
				float total = 0.f;
				for (int i = 1; i < path.size(); ++i) {
					total += 1.f;
					total += getTerrainPenalty(
					    move.terrainPenalty[int(grid_.at(path.at(i)).first)]);
					total += friendlyUnitOnWayPenalty(path.at(i));
				}
				return total;
			};
			auto collectConnections = [this](vu::Vector<Coordinate>& conn,
			                                 const Coordinate& curr) {
				static const vu::Vector<Coordinate> shifts = {
				    {0, 1}, {0, -1}, {1, 0}, {-1, 0}};
				for (vu::Vec2i shift : shifts) {
					auto testCoordinate = curr + shift;
					if (!this->grid_.inBounds(testCoordinate)) {
						continue;
					}
					conn.push_back(testCoordinate);
				}
			};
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
					float d = distance(start, coord);
					if (d < dist) {
						dist = d;
						goal = coord;
					}
				}
			}
			vu::Vector<Coordinate> path;
			vu::algo::aStar<Coordinate>(path, start, goal, collectConnections,
			                            distance, pathLength);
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
		return extraDelay;
	}

	int processAttack(Piece* unit, const Attack& attack) {
		auto attackerCoordinate = unitCoordinates_.at(unit);
		auto attackerTeam = unitTeam_.at(unit);

		// Collect potential targets
		struct t {
			Piece* unit;
			int distance;
		};
		vu::Vector<t> potentialTargets = {};
		for (auto& pair : unitTeam_) {
			if (pair.second == attackerTeam) {
				continue;
			}
			Piece* unit = pair.first;

			auto d = glm::abs(unitCoordinates_.at(unit) - attackerCoordinate);
			int distance = d.x + d.y;
			if (attack.range < distance) {
				continue;
			}
			potentialTargets.emplace_back(unit, distance);
		}
		if (potentialTargets.empty()) {
			LOG_TRACE << "No attack targets";
			return 0;
		}
		// Choose attack target

		// TODO: Randomize order of targets so that order comes from random
		// engine if multiple valid targets

		t* target = nullptr;
		switch (attack.target) {
		case (Target::RANDOM): {
			target = &potentialTargets.at(0);
		}
		case (Target::CLOSEST): {
			target = std::min_element(potentialTargets.begin(),
			                          potentialTargets.end(),
			                          [](const t& val1, const t& val2) {
				                          return val1.distance < val2.distance;
			                          });
			break;
		}
		case (Target::FARTHEST): {
			target = std::max_element(potentialTargets.begin(),
			                          potentialTargets.end(),
			                          [](const t& val1, const t& val2) {
				                          return val1.distance < val2.distance;
			                          });
			break;
		}
		default:
			throw std::runtime_error(std::string("Argument not handled: ") +
			                         TargetLabels::str(attack.target));
		}

		// Attack unit
		return attack.callback(target->unit, target->distance);
	}

	Grid grid_;
	Size size_;
	Size setupArea_;
	Coordinate teamSetup_[2];
	Coordinate teamDirection_[2];
	vu::Vector<ptr<Piece>> units_;
	std::multimap<uint64_t, Action*> actions_;
	std::map<Piece*, Coordinate> unitCoordinates_;
	std::map<Piece*, int> unitTeam_;
};
} // namespace

ptr<Board> make_board(Board::Size size,
                      Board::Size setupArea,
                      Board::Coordinate team1Setup,
                      Board::Coordinate team2Setup,
                      Board::Coordinate team1Direction,
                      Board::Coordinate team2Direction) {
	return ptr<Board>(new BoardImpl(size, setupArea, team1Setup, team2Setup,
	                                team1Direction, team2Direction));
}
