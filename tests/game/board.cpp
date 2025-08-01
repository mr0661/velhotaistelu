#include "../../src/game/board.h"

#include <gtest/gtest.h>
#include <type_traits>
#include <variant>
#include <vu/log/Logger.h>

namespace {

// Assertions
template <ActionType AT>
using Var = std::variant_alternative_t<int(AT), ActionTypeVariant>;
static_assert(std::is_same_v<Var<ActionType::PASS>, Pass>,
              "Should match (pass)");
static_assert(std::is_same_v<Var<ActionType::MOVE>, Move>,
              "Should match (move)");
static_assert(std::is_same_v<Var<ActionType::ATTACK>, Attack>,
              "Should match (attack)");
} // namespace

namespace {
std::string gridToString(Board::Grid grid) {
	std::string ret = "";
	for (int y = 0; y < grid.height(); ++y) {
		for (int x = 0; x < grid.width(); ++x) {
			char visual = '.';
			for (const Unit* unit : grid.at(x, y).second) {
				if (!unit->alive()) {
					visual = 'x';
				}
				else {
					visual = 'o';
					break;
				}
			}
			ret += visual;
		}
		ret += "\n";
	}
	return ret;
}
#define defaultTerrainPenalty {0, 1, 2, INT_MAX}
class TestUnit : public Unit {
	vu::Vector<Action> actions_;
	int hp;
	int damage;
	MovementStrategy ms;

public:
	TestUnit(int hp, int damage, MovementStrategy ms)
	    : hp(hp), damage(damage), ms(ms) {
		actions_.emplace_back(1, 1000, this, Move{ms, defaultTerrainPenalty});
		actions_.emplace_back(0, 1000, this,
		                      Attack{.callback = [this](Unit* target) {
			                      static_cast<TestUnit*>(target)->hp -= this->damage;
			                      return 0;
		                      }});
	}

	ptr<Unit> copy() const override {
		return ptr<Unit>(new TestUnit(hp, damage, ms));
	}
	vu::Vector<Action*> actions() override {
		vu::Vector<Action*> actionsPtr;
		for (auto& action : actions_) {
			actionsPtr.emplace_back(&action);
		}
		return actionsPtr;
	}

	bool alive() const override {
		return hp > 0;
	}
};

const auto BrittleForwardUnit = TestUnit(1, 1, MovementStrategy::FORWARD);
const auto ForwardUnit = TestUnit(2, 1, MovementStrategy::FORWARD);
} // namespace

TEST(boardTest, shouldInitBoardAndFight) {
	Board::Size boardSize = {4, 1};
	Board::Size startingAreaSize = {1, 1};
	Board::Coordinate team1Start = {0, 0};
	Board::Coordinate team2Start = {3, 0};
	Board::Coordinate team1Direction = {1, 0};
	Board::Coordinate team2Direction = {-1, 0};
	auto board = make_board(boardSize, startingAreaSize, team1Start, team2Start,
	                        team1Direction, team2Direction);
	board->addUnit(BrittleForwardUnit.copy(), {0, 0}, 0);
	board->addUnit(BrittleForwardUnit.copy(), {0, 0}, 1);

	ASSERT_EQ(BoardStatus::ONGOING, board->status());
	board->processTurn(); // attack (misses)
	board->processTurn(); // attack (misses)
	board->processTurn(); // move
	board->processTurn(); // move
	board->processTurn(); // attack
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}

TEST(boardTest, shouldInitBoardAndFightBigLine) {
	Board::Size boardSize = {8, 8};
	Board::Coordinate team1Start = {1, 1};
	Board::Coordinate team2Start = {6, 6};
	Board::Coordinate team1Direction = {0, 1};
	Board::Coordinate team2Direction = {0, -1};
	auto board = make_board(boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	for (int i = 0; i < 6; ++i) {
		board->addUnit(ForwardUnit.copy(), {i, 0}, 0);
		board->addUnit(BrittleForwardUnit.copy(), {i, 0}, 1);
	}
	ASSERT_EQ(BoardStatus::ONGOING, board->status());
	for (int i = 0; i < 10; ++i) {
		for (int j = 0; j < 16; ++j) {
			board->processTurn();
		}
		LOG_INFO << '\n' << gridToString(board->grid());
	}
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}
