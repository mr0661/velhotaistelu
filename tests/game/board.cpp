#include "../../src/game/board.h"

#include "vu/game/util/RandomEngine.h"

#include <gtest/gtest.h>
#include <type_traits>
#include <variant>
#include <vu/log/Logger.h>

namespace {
vug::RandomEngine re(0, 0);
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
const std::map<char, Terrain> TERRAIN_KEYS = {{'.', Terrain::DEFAULT},
                                              {':', Terrain::FOREST},
                                              {'!', Terrain::HILL},
                                              {'M', Terrain::MOUNTAIN}};

const std::map<Terrain, char> TERRAIN_SYMBOLS = [] {
	std::map<Terrain, char> retVal{};
	for (const auto& pair : TERRAIN_KEYS) {
		retVal[pair.second] = pair.first;
	}
	return retVal;
}();

std::string gridToString(Board::Grid grid) {
	std::string ret = "";
	for (int y = 0; y < grid.height(); ++y) {
		for (int x = 0; x < grid.width(); ++x) {
			char visual = TERRAIN_SYMBOLS.at(grid.at(x, y).first);
			for (const Piece* unit : grid.at(x, y).second) {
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
#define defaultTerrainPenalty                                                  \
	{TerrainDifficulty::DEFAULT, TerrainDifficulty::DIFFICULT,                 \
	 TerrainDifficulty::DIFFICULT, TerrainDifficulty::IMPASSABLE}
class TestPiece : public Piece {
	vu::Vector<Action> actions_;
	int hp;
	int damage;
	int range;
	MovementStrategy ms;
	Target target;

public:
	TestPiece(int hp,
	          int damage,
	          MovementStrategy ms,
	          int range = 1,
	          Target target = Target::RANDOM)
	    : hp(hp), damage(damage), range(range), ms(ms), target(target) {
		actions_.emplace_back(1, 1000, this,
		                      Move{.callback = movePattern,
		                           .strategy = ms,
		                           .terrainPenalty = defaultTerrainPenalty});
		actions_.emplace_back(0, 1000, this,
		                      Attack{.callback = attackPattern,
		                             .range = range,
		                             .target = target});
	}

	static int movePattern(Terrain, Terrain) {
		return 0;
	}

	static int
	attackPattern(PieceInfo attacker, AttackDistance, PieceInfo target) {
		static_cast<TestPiece*>(target.piece)->hp -=
		    static_cast<TestPiece*>(attacker.piece)->damage;
		return 0;
	}

	ptr<Piece> copy() const override {
		return ptr<Piece>(new TestPiece(hp, damage, ms, range, target));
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

const auto BrittleForwardPiece = TestPiece(1, 1, MovementStrategy::FORWARD);
const auto ForwardPiece = TestPiece(2, 1, MovementStrategy::FORWARD);
const auto ImmobilePiece = TestPiece(1, 0, MovementStrategy::STAY);
const auto SearchAndDestroyPiece = TestPiece(10, 10, MovementStrategy::SEARCH);
const auto ArcherPiece = TestPiece(10, 10, MovementStrategy::KEEP_DISTANCE, 2);
} // namespace

TEST(boardTest, shouldInitBoardAndFight) {
	Board::Size boardSize = {4, 1};
	Board::Size startingAreaSize = {1, 1};
	Board::Coordinate team1Start = {0, 0};
	Board::Coordinate team2Start = {3, 0};
	Board::Coordinate team1Direction = {1, 0};
	Board::Coordinate team2Direction = {-1, 0};
	auto board = make_board(re, boardSize, startingAreaSize, team1Start,
	                        team2Start, team1Direction, team2Direction);
	board->addPiece(BrittleForwardPiece.copy(), {0, 0}, 0);
	board->addPiece(BrittleForwardPiece.copy(), {0, 0}, 1);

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
	auto board = make_board(re, boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	for (int i = 0; i < 6; ++i) {
		board->addPiece(ForwardPiece.copy(), {i, 0}, 0);
		board->addPiece(BrittleForwardPiece.copy(), {i, 0}, 1);
	}
	ASSERT_EQ(BoardStatus::ONGOING, board->status());
	for (int i = 0; i < 10; ++i) {
		for (int j = 0; j < 16; ++j) {
			board->processTurn();
		}
		LOG_TRACE << '\n' << gridToString(board->grid());
	}
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}

TEST(boardTest, shouldFindImmobileUnit) {
	Board::Size boardSize = {8, 8};
	Board::Coordinate team1Start = {0, 0};
	Board::Coordinate team2Start = {7, 7};
	Board::Coordinate team1Direction = {0, 1};
	Board::Coordinate team2Direction = {0, -1};
	auto board = make_board(re, boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	board->setTerrain(".M......"
	                  ".M.MMMM."
	                  ".M.M...."
	                  ".M.M.MMM"
	                  ".M.M...."
	                  ".M.M.MM."
	                  ".M.M..M."
	                  "...MM.M.",
	                  TERRAIN_KEYS);
	board->addPiece(SearchAndDestroyPiece.copy(), {0, 0}, 0);
	board->addPiece(SearchAndDestroyPiece.copy(), {0, 1}, 0);
	ASSERT_EQ(board->grid().at(0, 0).second.size(), 1);
	ASSERT_EQ(board->grid().at(0, 1).second.size(), 1);
	board->addPiece(ImmobilePiece.copy(), {0, 0}, 1);
	for (int i = 0; i < 33; ++i) {
		for (int j = 0; j < 6; ++j) {
			board->processTurn();
		}
		LOG_TRACE << '\n' << gridToString(board->grid());
	}
	board->processTurn();
	LOG_TRACE << '\n' << gridToString(board->grid());
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
	ASSERT_EQ(board->grid().at(7, 7).second.size(), 1);
	ASSERT_EQ(board->grid().at(7, 6).second.size(), 1);
	ASSERT_EQ(board->grid().at(7, 4).second.size(), 1);
	EXPECT_FALSE(board->grid().at(7, 7).second.at(0)->alive());
	EXPECT_TRUE(board->grid().at(7, 6).second.at(0)->alive());
	EXPECT_TRUE(board->grid().at(7, 4).second.at(0)->alive());
}

TEST(boardTest, shouldBypassUnit) {
	Board::Size boardSize = {3, 3};
	Board::Coordinate team1Start = {0, 0};
	Board::Coordinate team2Start = {2, 2};
	Board::Coordinate team1Direction = {0, 1};
	Board::Coordinate team2Direction = {0, -1};
	auto board = make_board(re, boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	board->setTerrain("..."
	                  "..."
	                  "...",
	                  TERRAIN_KEYS);
	board->addPiece(SearchAndDestroyPiece.copy(), {1, 0}, 0);
	board->addPiece(ImmobilePiece.copy(), {1, 1}, 0);
	board->addPiece(ImmobilePiece.copy(), {1, 0}, 1);
	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 6; ++j) {
			board->processTurn();
		}
		LOG_TRACE << '\n' << gridToString(board->grid());
	}
	board->processTurn();
	LOG_TRACE << '\n' << gridToString(board->grid());
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}

TEST(boardTest, shouldShootOverObstacles) {
	Board::Size boardSize = {3, 3};
	Board::Coordinate team1Start = {1, 0};
	Board::Coordinate team2Start = {2, 2};
	Board::Coordinate team1Direction = {0, 1};
	Board::Coordinate team2Direction = {0, -1};
	auto board = make_board(re, boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	board->setTerrain("..."
	                  "MMM"
	                  "...",
	                  TERRAIN_KEYS);
	board->addPiece(ArcherPiece.copy(), {0, 0}, 0);
	board->addPiece(ImmobilePiece.copy(), {0, 0}, 1);
	for (int i = 0; i < 4; ++i) {
		board->processTurn();
		LOG_TRACE << '\n' << gridToString(board->grid());
	}
	board->processTurn();
	LOG_TRACE << '\n' << gridToString(board->grid());
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}

TEST(boardTest, shouldRetreat) {
	Board::Size boardSize = {3, 3};
	Board::Coordinate team1Start = {1, 1};
	Board::Coordinate team2Start = {2, 2};
	Board::Coordinate team1Direction = {0, 1};
	Board::Coordinate team2Direction = {0, -1};
	auto board = make_board(re, boardSize, {}, team1Start, team2Start,
	                        team1Direction, team2Direction);
	board->setTerrain("..."
	                  "..."
	                  "...",
	                  TERRAIN_KEYS);
	board->addPiece(ArcherPiece.copy(), {0, 0}, 0);
	board->addPiece(ImmobilePiece.copy(), {1, 0}, 1);
	board->addPiece(ImmobilePiece.copy(), {0, 1}, 1);
	board->addPiece(ImmobilePiece.copy(), {2, 1}, 1);
	for (int i = 0; i < 14; ++i) {
		board->processTurn();
		LOG_TRACE << '\n' << gridToString(board->grid());
	}
	board->processTurn();
	LOG_TRACE << '\n' << gridToString(board->grid());
	EXPECT_EQ(1, board->grid().at({0, 1}).second.size());
	EXPECT_EQ(1, board->grid().at({2, 1}).second.size());
	EXPECT_EQ(1, board->grid().at({1, 0}).second.size());
	EXPECT_EQ(1, board->grid().at({1, 2}).second.size());
	EXPECT_NE(BoardStatus::ONGOING, board->status()) << "Game didn't stop";
}
