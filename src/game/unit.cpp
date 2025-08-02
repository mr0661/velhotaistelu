#include "unit.h"

#include "board.h"

#include <algorithm>
#include <stdexcept>

namespace {
#define defaultTerrainPenalty {0, 1, 2, INT_MAX}

class Militia : public Unit {
public:
	Militia() : Unit() {
	}
};
class InfantryMelee : public Unit {};
class InfantryArchers : public Unit {};
class InfantryPikes : public Unit {};
class InfantryManAtArms : public Unit {};
class HorseMelee : public Unit {};
class HorseArcher : public Unit {};
class HorseManAtArms : public Unit {};
} // namespace

Unit::Unit() {
	// Add basic action
	// move:
	actions_.emplace_back(
	    1, 1000, this, Move{MovementStrategy::SEARCH, defaultTerrainPenalty});
	move_ = &actions_.back();
	// attack:
	actions_.emplace_back(
	    0, 1000, this,
	    Attack{.callback = [this](Piece* target, AttackDistance distance) {
		    Unit* t = dynamic_cast<Unit*>(target);
		    t->preAttackResponse(this, std::get<Attack>(this->attack_->details),
		                         distance);
		    this->attack(t, distance);
		    t->postAttackResponse(
		        this, std::get<Attack>(this->attack_->details), distance);
		    return 0;
	    }});
	attack_ = &actions_.back();
}

ptr<Piece> Unit::copy() const {
	return ptr<Piece>(new Unit(*this));
}
vu::Vector<Action*> Unit::actions() {
	vu::Vector<Action*> actionsPtr;
	for (auto& action : actions_) {
		actionsPtr.emplace_back(&action);
	}
	return actionsPtr;
}

bool Unit::alive() const {
	return hp > 0;
}

void Unit::addStandardMove() {
	if (move_ != nullptr) {
		throw std::runtime_error("standard move added twice");
	}
}

void Unit::addStandardAttack() {
	if (attack_ != nullptr) {
		throw std::runtime_error("standard attack added twice");
	}
}

void Unit::preAttackResponse(Unit* attacker,
                             const Attack& attack,
                             AttackDistance distance) {
}

void Unit::attack(Unit* target, AttackDistance distance) {
	auto effectiveArmor = std::clamp(-10, target->armor_ - piercing_, 95);
	auto actualDamage = (100 - effectiveArmor) * damage_ / 100;
	target->hp -= actualDamage;
}

void Unit::postAttackResponse(Unit* attacker,
                              const Attack& attack,
                              AttackDistance distance) {
}

int& Unit::basicDamage() {
	return damage_;
}
int& Unit::basicPiercing() {
	return piercing_;
}
int& Unit::basicArmor() {
	return armor_;
}
int& Unit::basicRange() {
	return std::get<Attack>(attack_->details).range;
}
int& Unit::basicMoveSpeed() {
	return move_->delay;
}
MovementStrategy& Unit::basicMovementStrategy() {
	return std::get<Move>(move_->details).strategy;
}
int& Unit::basicAttackSpeed() {
	return attack_->delay;
}
int& Unit::basicMoveIniative() {
	return move_->initiative;
}
int& Unit::basicAttackIniative() {
	return attack_->initiative;
}
ptr<Unit> makeMilitia() {
	return make_ptr<Militia>();
}
ptr<Unit> makeInfantryMelee() {
	return make_ptr<InfantryMelee>();
}
ptr<Unit> makeInfantryPikes() {
	return make_ptr<InfantryPikes>();
}
ptr<Unit> makeInfantryArchers() {
	return make_ptr<InfantryArchers>();
}
ptr<Unit> makeInfantryManAtArms() {
	return make_ptr<InfantryManAtArms>();
}
ptr<Unit> makeHorseMelee() {
	return make_ptr<HorseMelee>();
}
ptr<Unit> makeHorseArchers() {
	return make_ptr<HorseArcher>();
}
ptr<Unit> makeHorseManAtArms() {
	return make_ptr<HorseManAtArms>();
}
