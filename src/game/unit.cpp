#include "unit.h"

ptr<Piece> Unit::copy() const {
	return make_ptr<Unit>();
}
vu::Vector<Action*> Unit::actions() {
	return {};
}
bool Unit::alive() const {
	return false;
}
ptr<Unit> Unit::make(UnitInfo info) {
	(void)info;
	return make_ptr<Unit>();
}
