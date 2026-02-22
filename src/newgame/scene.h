#pragma once
#include "board.h"
#include "datatypes.h"
#include "unit.h"

#include <vu/datatypes/Vector.h>

class Scene {
public:
	void addUnit(const Unit::Info& info, Coordinate location, Team team);
	void setTerrain(const std::string& ter, const Board::TerrainMappings& map);

	vu::Vector<Unit>& units();
	Board& board();

	// Progress all units by given time
	void progress(Time newTime);

private:
	ptr<Board> board_;
	vu::Vector<Unit> units_;
};
