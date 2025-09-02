#include "../../src/newgame/board.h"

#include "vu/game/util/RandomEngine.h"

#include <gtest/gtest.h>

namespace {
const Board::TerrainMappings maps = {'.', '^', '\'', '!', '~'};
const TerrainPenalty terP = {1, 2, 4, -1, 8};
const TeamPenalty team1P = {4, 0, 0};
const TeamPenalty team2P = {0, 4, 0};
vug::RandomEngine re;
} // namespace

TEST(boardTest, shouldInitTerrain) {
	std::string terrain2x3Invalid = "!VALID";
	std::string terrain3x3Invalid = "....K....";
	std::string terrain2x3 = ".^"
	                         "'!"
	                         "~.";
	std::string terrain3x3 = ".^."
	                         "'!."
	                         "~..";
	ASSERT_EQ(terrain2x3.size(), terrain2x3Invalid.size());
	ASSERT_EQ(terrain3x3.size(), terrain3x3Invalid.size());
	EXPECT_NO_THROW({ Board::make(re, {2, 3}, terrain2x3, maps); });
	EXPECT_NO_THROW({ Board::make(re, {3, 3}, terrain3x3, maps); });
	EXPECT_ANY_THROW({ Board::make(re, {2, 3}, terrain3x3, maps); });
	EXPECT_ANY_THROW({ Board::make(re, {3, 3}, terrain2x3, maps); });
	EXPECT_ANY_THROW({ Board::make(re, {2, 3}, terrain2x3Invalid, maps); });
	EXPECT_ANY_THROW({ Board::make(re, {3, 3}, terrain3x3Invalid, maps); });

	Size s = {2, 3};
	auto b = Board::make(re, s, terrain2x3, maps);
	ASSERT_EQ(s, b->terrainGrid().size());
	int i = 0;
	for (int y = 0; y < s.y; ++y) {
		for (int x = 0; x < s.x; ++x) {
			EXPECT_EQ(terrain2x3[i], maps[b->terrain({x, y})]);
			++i;
		}
	}
}

TEST(boardTest, shouldFindRoute) {
	std::string terrain = ".!..."
	                      ".!.!."
	                      ".!.!."
	                      ".!.!."
	                      "...!.";
	auto board = Board::make(re, {5, 5}, terrain, maps);

	EXPECT_EQ(5, board->findRoute({0, 0}, {0, 4}, terP, team1P, 255).size());
	EXPECT_EQ(13, board->findRoute({0, 0}, {4, 0}, terP, team1P, 255).size());
	EXPECT_EQ(17, board->findRoute({0, 0}, {4, 4}, terP, team1P, 355).size());
}

TEST(boardTest, shouldFindRouteDifficultTerrain) {
	std::string terrain = ".!..."
	                      ".!.!."
	                      ".'.'."
	                      ".!.!."
	                      "...!.";
	auto board = Board::make(re, {5, 5}, terrain, maps);

	EXPECT_EQ(5, board->findRoute({0, 0}, {0, 4}, terP, team1P, 255).size());
	EXPECT_EQ(9, board->findRoute({0, 0}, {4, 0}, terP, team1P, 255).size());
	EXPECT_EQ(9, board->findRoute({0, 0}, {4, 4}, terP, team1P, 255).size());
}

TEST(boardTest, shouldAddAndMovePiece) {
	std::string terrain = "....."
	                      "....."
	                      "....."
	                      "....."
	                      ".....";
	Size size = {5, 5};
	auto board = Board::make(re, size, terrain, maps);

	for (int i = 0; i < size.x * size.y; ++i) {
		ASSERT_EQ(0, board->pieceGrid().at(i).size());
	}

	Coordinate start = {2, 2};
	Coordinate step1 = {2, 3};
	Coordinate step2 = {3, 3};
	board->addPiece(Piece{.id = 0, .location = start, .team = Team::TEAM_1});
	EXPECT_EQ(1, board->pieceGrid().at(start).size());
	EXPECT_EQ(0, board->pieceGrid().at(step1).size());
	EXPECT_EQ(0, board->pieceGrid().at(step2).size());
	EXPECT_EQ(1, board->pieces(start).size());
	EXPECT_EQ(0, board->pieces(step1).size());
	EXPECT_EQ(0, board->pieces(step2).size());
	board->move(0, step1);
	EXPECT_EQ(0, board->pieceGrid().at(start).size());
	EXPECT_EQ(1, board->pieceGrid().at(step1).size());
	EXPECT_EQ(0, board->pieceGrid().at(step2).size());
	EXPECT_EQ(0, board->pieces(start).size());
	EXPECT_EQ(1, board->pieces(step1).size());
	EXPECT_EQ(0, board->pieces(step2).size());
	board->move(0, step2);
	EXPECT_EQ(0, board->pieceGrid().at(start).size());
	EXPECT_EQ(0, board->pieceGrid().at(step1).size());
	EXPECT_EQ(1, board->pieceGrid().at(step2).size());
	EXPECT_EQ(0, board->pieces(start).size());
	EXPECT_EQ(0, board->pieces(step1).size());
	EXPECT_EQ(1, board->pieces(step2).size());
}

TEST(boardTest, shouldFindPieces) {
	std::string terrain = "....."
	                      "....."
	                      "....."
	                      ".....";
	Size size = {5, 4};
	auto board = Board::make(re, size, terrain, maps);

	board->addPiece(Piece{.id = 0, .location = {2, 1}, .team = Team::TEAM_1});
	board->addPiece(Piece{.id = 1, .location = {2, 2}, .team = Team::TEAM_2});
	board->addPiece(Piece{.id = 2, .location = {3, 1}, .team = Team::TEAM_1});
	board->addPiece(Piece{.id = 3, .location = {3, 2}, .team = Team::TEAM_2});
	board->addPiece(Piece{.id = 4, .location = {1, 1}, .team = Team::TEAM_1});
	board->addPiece(Piece{.id = 5, .location = {1, 2}, .team = Team::TEAM_2});

	auto piecesTeam1 = board->findPieces({
	    .searchStart = {2, 1},
	    .maxDistance = 2,
	    .valid = [&](Piece p, Distance d) { return p.team == Team::TEAM_1; },
	});
	auto piecesTeam2ExcludingId1 = board->findPieces({
	    .searchStart = {2, 1},
	    .maxDistance = 2,
	    .valid =
	        [&](Piece p, Distance d) {
		        return p.team == Team::TEAM_2 && p.id != 1;
	        },
	});
	auto piecesTeam2NearEdge = board->findPieces({
	    .searchStart = {3, 2},
	    .maxDistance = 1,
	    .valid = [&](Piece p, Distance d) { return p.team == Team::TEAM_2; },
	});
	auto mostPiecesNearEdge = board->findPieces({
	    .searchStart = {3, 2},
	    .maxDistance = 2,
	});
	auto piecesNearEdge = board->findPieces({
	    .searchStart = {3, 2},
	    .maxDistance = 1,
	});
	auto pieceNearEdge = board->findPieces({
	    .searchStart = {3, 2},
	    .maxDistance = 0,
	});
	EXPECT_EQ(3, piecesTeam1.size());
	EXPECT_EQ(2, piecesTeam2ExcludingId1.size());
	EXPECT_EQ(5, mostPiecesNearEdge.size());
	EXPECT_EQ(3, piecesNearEdge.size());
	EXPECT_EQ(1, pieceNearEdge.size());
}
