#pragma once
#include "board.h"
#include "datatypes.h"

#include <vu/datatypes/Vector.h>

class Scene;

class Unit {
public:
	using Info = UnitInfo;
	Unit(const Info& info, Piece piece, Scene& scene);

	// Progress unit state to the given time:
	//   return Time when unit wants to move next
	Time progress(Time newTime);
	bool alive() const;

	// Internal statistics affecting unit currently
	Info& stats();
	const Info& stats() const;

	// Stats that unit is set to at beginning of the battle
	Info& persistentStats();
	const Info& persistentStats() const;

private:
	Info info_;
	Piece myPiece_;
	Scene& scene_;
};
