#include "board.h"

class Unit : public Piece {
public:
	~Unit() = default;
	ptr<Piece> copy() const override;
	vu::Vector<Action*> actions() override;
	bool alive() const override;

	int hp{};

protected:
	Unit();
	virtual void preAttackResponse(Unit* attacker,
	                               const Attack& attack,
	                               AttackDistance dist);
	virtual void attack(Unit* target, AttackDistance dist);
	virtual void postAttackResponse(Unit* attacker,
	                                const Attack& attack,
	                                AttackDistance dist);

	int& basicDamage();
	int& basicPiercing();
	int& basicArmor();
	int& basicRange();
	int& basicMoveSpeed();
	MovementStrategy& basicMovementStrategy();
	int& basicAttackSpeed();
	int& basicMoveIniative();
	int& basicAttackIniative();

	vu::Vector<Action> actions_{};

private:
	int damage_;
	int armor_;
	int piercing_;
	Action* move_ = nullptr;
	Action* attack_ = nullptr;
};

/** Cheap units with little competence */
ptr<Unit> makeMilitia();

/** Competent infantry */
ptr<Unit> makeInfantryMelee();

/** Competent infantry with long pikes */
ptr<Unit> makeInfantryPikes();

/** Competent infantry archers */
ptr<Unit> makeInfantryArchers();

/** Professional heavily armed infantry with melee */
ptr<Unit> makeInfantryManAtArms();

/** Competent calvalry with melee weapons */
ptr<Unit> makeHorseMelee();

/** Competent calvalry with bows */
ptr<Unit> makeHorseArchers();

/** Professional cavalry */
ptr<Unit> makeHorseManAtArms();
