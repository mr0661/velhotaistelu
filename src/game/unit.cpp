#include "unit.h"

#include "board.h"
#include "unitinfo.h"
#include "vu/log/Logger.h"

#include <algorithm>
#include <cmath>
namespace {
// At the same time, only limited amount of units can be effective
constexpr int effectiveUnitsCount = 25;
bool canPayCost(UnitInfo& info, ResourceType type) {
	return info.resources[type].amount >= info.attack.costs[type];
}
void applyCost(UnitInfo& info, ResourceType type) {
	info.resources[type].amount -= info.attack.costs[type];
}
void applyMoraleToDamage(int& damage, const Unit& unit) {
	// Attacker morale affects damage
	int base = unit.persistentStats().resources[ResourceType::MORALE].amount;
	if (base > 0) {
		int current = unit.stats().resources[ResourceType::MORALE].amount;
		double ratio = std::clamp(double(current) / double(base), 0.1, 1.1);
		damage = std::ceil(damage * ratio);
	}
}
void applyStaminaToDamage(int& damage, const Unit& unit) {
	// Attacker stamina affects damage
	int b = unit.persistentStats().resources[ResourceType::STAMINA].amount;
	if (b > 0) {
		double current = unit.stats().resources[ResourceType::STAMINA].amount;
		double base = b;
		double effectiveUnitsRatio = std::max(
		    (double)unit.stats().resources[ResourceType::UNITS].amount /
		        (double)effectiveUnitsCount,
		    1.0);
		// Because of unit rotation, stamina doesn't affect before unit count is
		// low enough. Otherwise stamina has linear effect on ability to figth
		double ratio =
		    std::clamp(effectiveUnitsRatio * current / base, 0.0, 1.0);
		damage = std::ceil(damage * ratio);
	}
}

void applyTroopsToDamage(int& damage, const Unit& unit) {
	// Attacker unit count affects damage
	damage *= std::min(effectiveUnitsCount,
	                   unit.stats().resources[ResourceType::UNITS].amount);
}
void applySkillDifferenceToDamage(int& damage,
                                  const Unit& attacker,
                                  const Unit& defender,
                                  int distance) {
	bool ranged = distance > 1;
	int aSkill = attacker.stats().skills[ranged ? SkillType::ATTACK_RANGED
	                                            : SkillType::ATTACK_MELEE];
	int dSkill = defender.stats().skills[ranged ? SkillType::DEFENCE_RANGED
	                                            : SkillType::DEFENCE_MELEE];
	if (aSkill == dSkill) {
		return;
	}
	aSkill = std::max(aSkill, 0);
	dSkill = std::max(dSkill, 0);
	auto adjust = [](double x) { return std::sqrt(x + 4.0) / 2.0 - 1.0; };
	double ratio = std::clamp(adjust(aSkill) / adjust(dSkill), 0.5, 2.0);
	damage = std::ceil(damage * ratio);
}

void applyArmorToDamage(int& damage, const Unit& unit) {
	int minDamage = 1 + damage / 10;
	int newDamage =
	    damage -
	    std::max(unit.stats().resources[ResourceType::ARMOR].amount, -20);
	damage = std::max(minDamage, newDamage);
}
void damageHP(Unit& unit, int damage) {
	unit.stats().resources[ResourceType::HP].amount -= damage;
}
void damageMorale(Unit& unit, int damage) {
	int b = unit.persistentStats().resources[ResourceType::MORALE].amount;
	if (b > 0) {
		int troops = unit.stats().resources[ResourceType::UNITS].amount;
		// Big troop count protects morale
		if (troops > 100) {
			damage = 0;
		}
		else if (troops > 50) {
			damage /= 4;
		}
		else if (troops > 25) {
			damage /= 2;
		}
		else if (troops > 10) {
			damage *= 2;
			damage /= 3;
		}
		// Lost unit increase total moral loss
		if (unit.persistentStats().resources[ResourceType::UNITS].amount / 2 <
		    troops) {
			damage *= 2;
		}

		unit.stats().resources[ResourceType::MORALE].amount -= damage;
	}
}
void damageStamina(Unit& unit, int damage) {
	int b = unit.persistentStats().resources[ResourceType::STAMINA].amount;
	if (b > 0) {
		unit.stats().resources[ResourceType::STAMINA].amount -= damage;
	}
}
void updateTroopCount(Unit& unit) {
	double hp = unit.stats().resources[ResourceType::HP].amount;
	double hpMax = unit.persistentStats().resources[ResourceType::HP].amount;
	double damageRatio = std::clamp(1.0 - double(hp) / double(hpMax), 0.0, 1.0);

	double troopLossRatio = std::pow(damageRatio, 4.0);
	double troops =
	    unit.persistentStats().resources[ResourceType::UNITS].amount *
	    (1.0 - troopLossRatio);

	unit.stats().resources[ResourceType::UNITS].amount = int(std::ceil(troops));
}
void assault(Unit* attacker,
             Terrain attackerTerrain,
             AttackDistance& distance,
             Unit* defender,
             Terrain defenderTerrain) {
	UnitInfo& a = attacker->stats();
	UnitInfo& d = defender->stats();
	UnitInfo& aBase = attacker->persistentStats();
	UnitInfo& dBase = defender->persistentStats();
	for (int i = 0; i < (int)ResourceType::SIZE; ++i) {
		applyCost(a, (ResourceType)i);
	}
	int damage = a.attack.damage;
	applyMoraleToDamage(damage, *attacker);
	applyStaminaToDamage(damage, *attacker);
	applyArmorToDamage(damage, *defender);
	applySkillDifferenceToDamage(damage, *attacker, *defender, distance);

	applyTroopsToDamage(damage, *attacker);

	damageHP(*defender, damage);
	damageMorale(*defender, damage);
	damageStamina(*defender, damage);
	updateTroopCount(*defender);
}
void preAssault(Unit* attacker,
                Terrain attackerTerrain,
                AttackDistance& distance,
                Unit* defender,
                Terrain defenderTerrain) {
	UnitInfo& a = attacker->stats();
	UnitInfo& d = attacker->stats();
}
void postAssault(Unit* attacker,
                 Terrain attackerTerrain,
                 AttackDistance& distance,
                 Unit* defender,
                 Terrain defenderTerrain) {
	UnitInfo& a = attacker->stats();
	UnitInfo& d = attacker->stats();
}
} // namespace
Unit::Unit(UnitInfo info)
    : actions_(), currentStats_(info), persistentStats_(info), attack_(),
      move_() {
	attack_.details = Attack{.callback = attack};
	move_.details = Move{.callback = move};
	actions_.push_back(&attack_);
	actions_.push_back(&move_);
	attack_.unit = this;
	move_.unit = this;
	updateBasicMoves();
}

ptr<Piece> Unit::copy() const {
	return make_ptr<Unit>(UnitInfo{persistentStats_});
}

vu::Vector<Action*> Unit::actions() {
	return actions_;
}

bool Unit::alive() const {
	return currentStats_.resources[ResourceType::HP].amount > 0;
}
UnitInfo& Unit::stats() {
	return currentStats_;
}

const UnitInfo& Unit::stats() const {
	return currentStats_;
}

UnitInfo& Unit::persistentStats() {
	return persistentStats_;
}

const UnitInfo& Unit::persistentStats() const {
	return persistentStats_;
}
void Unit::resetStats() {
	currentStats_ = persistentStats_;
}
void Unit::updateBasicMoves() {
	attack_.initiative = currentStats_.attack.init;
	attack_.delay = currentStats_.attack.speed;
	Attack& att = std::get<Attack>(attack_.details);
	att.target = Target::RANDOM;
	att.range = currentStats_.attack.range;

	move_.initiative = currentStats_.move.init;
	move_.delay = currentStats_.move.speed;
	Move& mov = std::get<Move>(move_.details);
	mov.strategy = currentStats_.move.strategy;
}

const int Unit::attack(PieceInfo attackerInfo,
                       AttackDistance distance,
                       PieceInfo defenderInfo) {
	Unit* a = static_cast<Unit*>(attackerInfo.piece);
	Terrain at = attackerInfo.terrain;
	Unit* d = static_cast<Unit*>(defenderInfo.piece);
	Terrain dt = defenderInfo.terrain;
	auto dead = [&]() { return !a->alive() || !d->alive(); };

	if (!dead()) {
		preAssault(a, at, distance, d, dt);
	}
	if (!dead()) {
		assault(a, at, distance, d, dt);
	}
	if (!dead()) {
		postAssault(a, at, distance, d, dt);
	}

	a->updateBasicMoves();
	d->updateBasicMoves();
	return 0;
}
const int Unit::move(Terrain start, Terrain end) {
	return 0;
}
