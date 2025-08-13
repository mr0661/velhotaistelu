#pragma once
#include "board.h"
#include "unitinfo.h"

class Unit : public Piece {
public:
	~Unit() = default;
	ptr<Piece> copy() const override;
	vu::Vector<Action*> actions() override;
	bool alive() const override;
	static ptr<Unit> make(UnitInfo info);
};
