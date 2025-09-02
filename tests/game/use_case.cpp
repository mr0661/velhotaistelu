#include "../../src/game/unit.h"
#include "vu/datatypes/Vector.h"
#include "vu/game/util/RandomEngine.h"
#include "vu/log/Logger.h"

#include <gtest/gtest.h>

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

std::string gridToString(const Board::Grid& grid) {
	std::string ret = "";
	for (int y = 0; y < grid.height(); ++y) {
		for (int x = 0; x < grid.width(); ++x) {
			char visual = TERRAIN_SYMBOLS.at(grid.at(x, y).first);
			// LOG_INFO << "\033[1;41;34mbold red text\033[0m aaa";
			int color = 0;
			for (const Piece* piece : grid.at(x, y).second) {
				const Unit* unit = static_cast<const Unit*>(piece);
				if (!unit->alive()) {
					visual = 'x';
				}
				else {
					color = unit->team ? 32 : 34;
					int hp =
					    10 * unit->stats().resources[ResourceType::HP].amount /
					        unit->persistentStats()
					            .resources[ResourceType::HP]
					            .amount -
					    1;
					visual = '0' + hp;
					break;
				}
			}
			ret += "\33[0;";
			ret += std::to_string(color);
			ret += "m";
			ret += visual;
		}
		ret += "\n";
	}
	return ret;
}
// Define armies
struct Army {
	std::string description;
	vu::Vector<std::string> units;
};

const std::string nothing = "";            // empty spot
const std::string peasant = "human";       // Human of no considerable talent
const std::string meleeSw = "sword-human"; // Human armed with a sword
const std::string meleeAx = "axe-human";   // Human armed with an axe
const std::string rangedB = "bow-human";   // Human armed with a bow
const Army peasants =
    Army{.description = "Peasants",
         .units = {peasant, peasant, peasant, peasant, peasant, //
                   peasant, peasant, peasant, peasant, peasant}};
const Army competent =
    Army{.description = "Competent",
         .units = {rangedB, rangedB, rangedB, rangedB, rangedB, //
                   meleeSw, meleeSw, meleeSw, meleeSw, meleeSw}};
const Army horde =
    Army{.description = "Horde",
         .units = {meleeSw, meleeSw, meleeAx, meleeSw, peasant, //
                   meleeSw, meleeAx, meleeSw, meleeAx, peasant, //
                   peasant, peasant, peasant, meleeSw, peasant}};
const Army archers =
    Army{.description = "Archers",
         .units = {rangedB, rangedB, rangedB, rangedB, rangedB, //
                   rangedB, rangedB, rangedB, rangedB, rangedB}};

enum ArmyId : int { NONE = -1, ARMY1 = 0, ARMY2 = 1, EITHER = 2 };
struct Result {
	std::string description;
	Army army1;
	Army army2;
	ArmyId winner;
	int minTurns;
	int maxTurns;
	friend void PrintTo(const Result& res, std::ostream* os) {
		std::string a1 = res.army1.description;
		std::string a2 = res.army2.description;
		*os << "(" << a1 << " vs " << a2 << ")";
	}
};

const vu::Vector<Result> results = {
    Result{.description = "Peasants fight each other",
           .army1 = peasants,
           .army2 = peasants,
           .winner = EITHER,
           .minTurns = 122222,
           .maxTurns = 122222},
    Result{.description = "Peasants fight professional army",
           .army1 = peasants,
           .army2 = competent,
           .winner = ARMY2,
           .minTurns = 122222,
           .maxTurns = 122222},
    Result{.description = "Peasants fight horde",
           .army1 = peasants,
           .army2 = horde,
           .winner = ARMY2,
           .minTurns = 122222,
           .maxTurns = 122222},
    Result{.description = "Professional army faces horde",
           .army1 = competent,
           .army2 = horde,
           .winner = ARMY1,
           .minTurns = 122222,
           .maxTurns = 122222},
    Result{.description = "Archers faces horde",
           .army1 = archers,
           .army2 = horde,
           .winner = ARMY2,
           .minTurns = 122222,
           .maxTurns = 122222},
};
} // namespace
class UseCaseFightFixture : public testing::TestWithParam<Result> {
public:
	const Result& res = GetParam();
	ptr<Board> board;
	vug::RandomEngine re{0, 0};

public:
	UseCaseFightFixture() {
		vu::Vector<std::string> configFiles = {DATA_DIR "/units.yaml"};
		UnitInfoContainer unitInfos;
		for (const auto& f : configFiles) {
			unitInfos.addConfig(f);
		}
		unitInfos.parse();
		std::map<std::string, ptr<Unit>> units;
		units[nothing] = nullptr;
		for (const auto& info : unitInfos.names()) {
			units[info.first] = make_ptr<Unit>(info.second);
		}

		auto maxUnits =
		    std::max(res.army1.units.size(), res.army2.units.size());
		const int setupAreaWidth = 5;
		const int setupAreaDepth = maxUnits / setupAreaWidth;
		const int middlePadding = 5;
		const int backPadding = 2;
		const int sidePadding = 5;

		Board::Size setupArea = {setupAreaWidth, setupAreaDepth};

		Board::Size size = {setupAreaWidth + 2 * sidePadding,
		                    2 * backPadding + middlePadding +
		                        2 * setupAreaDepth};
		Board::Coordinate team1Setup = {sidePadding, backPadding};
		Board::Coordinate team2Setup =
		    size - Board::Coordinate{sidePadding, backPadding} - 1;
		Board::Coordinate team1Direction = {0, 1};
		Board::Coordinate team2Direction = {0, -1};

		board = make_board(re, size, setupArea, team1Setup, team2Setup,
		                   team1Direction, team2Direction);
		auto insertUnits = [&](const Army& army, int team) {
			int idx = 0;
			for (const std::string& pieceName : army.units) {
				Board::Coordinate setupLocation = {idx % setupAreaWidth,
				                                   idx / setupAreaWidth};
				++idx;
				const auto& piece = units.at(pieceName);
				if (!units.at(pieceName)) {
					continue;
				}
				board->addPiece(units.at(pieceName)->copy(), setupLocation,
				                team);
			}
		};

		insertUnits(res.army1, 0);
		insertUnits(res.army2, 1);
	}
};

TEST_P(UseCaseFightFixture, shouldInitializeBattle) {
	board->processTurn();
}
TEST_P(UseCaseFightFixture, shouldFightTheBattle) {
	int turn;
	for (turn = 0; turn < res.maxTurns; ++turn) {
		if (board->processTurn() != BoardStatus::ONGOING) {
			break;
		}
		if (!(turn % 10)) {
			LOG_INFO << gridToString(board->grid());
		}
	}
	LOG_INFO << gridToString(board->grid());
	EXPECT_LE(turn, res.minTurns);
	if (res.winner != EITHER) {
		EXPECT_EQ(res.winner, board->winner());
	}
}
INSTANTIATE_TEST_SUITE_P(
    FF,
    UseCaseFightFixture,
    ::testing::ValuesIn(results),
    [](const testing::TestParamInfo<UseCaseFightFixture::ParamType>& info) {
	    std::string retVal = info.param.description;
	    std::replace(retVal.begin(), retVal.end(), ' ', '_');
	    return retVal;
    });
