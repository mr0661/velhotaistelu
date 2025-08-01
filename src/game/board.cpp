#include "board.h"

#include "vu/log/Logger.h"

#include <algorithm>
#include <glm/geometric.hpp>
#include <glm/gtx/norm.hpp>
#include <map>
#include <stdexcept>
#include <vu/datatypes/Vector.h>

namespace {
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
				nextTime += processMove(currentAction->unit,
				                        std::get<Move>(currentAction->details));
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
			break;
		}
		default: {
			throw std::runtime_error("Movement strategy not implemented");
		}
		}

		// Check if target is free to move to
		if (!grid_.inBounds(newCoordinate)) {
			LOG_TRACE << "Piece tried to move out of bounds: " << startCoordinate
			          << " -> " << newCoordinate;
			return 0; // Nothing to do, trying to move out of bounds
		}
		for (const Piece* unit : grid_.at(newCoordinate).second) {
			if (unit->alive()) {
				LOG_TRACE << "Piece tried to move to occupied location: "
				          << startCoordinate << " -> " << newCoordinate;
				return 0; // Nothing to do, movement target is occupied by alive
				          // unit
			}
		}

		// Move unit (update look-up coordinate, and change location at grid)
		unitCoordinates_[unit] = newCoordinate;
		grid_.at(startCoordinate).second.removeElements(unit);
		grid_.at(newCoordinate).second.push_back(unit);
		return move.terrainPenalty[int(grid_.at(newCoordinate).first)];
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

		Piece* target = nullptr;
		switch (attack.target) {
		case (Target::RANDOM): {
			target = potentialTargets.at(0).unit;
		}
		case (Target::CLOSEST): {
			target = std::min_element(potentialTargets.begin(),
			                          potentialTargets.end(),
			                          [](const t& val1, const t& val2) {
				                          return val1.distance < val2.distance;
			                          })
			             ->unit;
			break;
		}
		case (Target::FARTHEST): {
			target = std::max_element(potentialTargets.begin(),
			                          potentialTargets.end(),
			                          [](const t& val1, const t& val2) {
				                          return val1.distance < val2.distance;
			                          })
			             ->unit;
			break;
		}
		default:
			throw std::runtime_error(std::string("Argument not handled: ") +
			                         TargetLabels::str(attack.target));
		}

		// Attack unit
		return attack.callback(target);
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
