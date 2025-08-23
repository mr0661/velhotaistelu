#pragma once
#include "board.h"
#include "unitinfo.h"

class Unit : public Piece {
public:
	explicit Unit(UnitInfo info);
	~Unit() = default;
	ptr<Piece> copy() const;

	vu::Vector<Action*> actions() final;
	bool alive() const final;

	// Internal statistics affecting unit currently
	UnitInfo& stats();
	const UnitInfo& stats() const;

	// Stats that unit is set to at beginning of the battle
	UnitInfo& persistentStats();
	const UnitInfo& persistentStats() const;

	// reset stats to persistent
	void resetStats();

	// Basic attack action of unit
	static const int
	attack(PieceInfo attacker, AttackDistance distance, PieceInfo target);

	// Basic move action of unit
	static const int move(Terrain start, Terrain end);

protected:
	void updateBasicMoves();
	vu::Vector<Action*> actions_;
	UnitInfo currentStats_;
	UnitInfo persistentStats_;
	Action attack_;
	Action move_;
};
