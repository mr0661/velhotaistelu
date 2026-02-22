#pragma once

#include "datatypes.h"

#include <filesystem>
#include <map>
#include <vu/datatypes/Array.h>
#include <vu/datatypes/EnumStringMapping.h>
#include <vu/datatypes/Vector.h>

VU_MAKE_ENUM(Race, UNDEFINED, HUMAN);
VU_MAKE_ENUM(AbilityType,
             SPEED,
             UNITS,
             HP,
             STAMINA,
             MORALE,
             ATTACK,
             DEFEND,
             ARMOR,
             SIZE);

VU_MAKE_ENUM(MovementStrategy, MOVE_TOWARDS, KEEP_DISTANCE, ESCAPE, SIZE);

using Count = int;
using Damage = double;
struct Ability {
	Count amount{};
	Count regenAmount{};
};

struct Resource {
	Count cost{};
	Count requirement{};
};

struct Attack {
	Damage damage{};
	Distance minRange = 1;
	Distance maxRange = 1;
	Count attackerMax{};
	vu::Array<Count, AbilityType::SIZE> resources = {};
};

struct Move {
	MovementStrategy strategy = MovementStrategy::ESCAPE;
	bool followUpAttack = false;
};

struct UnitInfo {
	std::string name{};
	std::string info{};
	Race race{};
	vu::Array<Ability, AbilityType::SIZE> abilities;
	vu::Vector<Attack> attacks;
	vu::Vector<Move> moves;
};

struct UnitInfoContainerPtr;
class UnitInfoContainer {
public:
	UnitInfoContainer();
	~UnitInfoContainer();

	// Add configs
	void addConfig(const std::filesystem::path& file);

	// Parse configs, no more configs can be added
	void parse();

	// Get unit info mappings
	const std::map<std::string, UnitInfo>& names() const;

private:
	ptr<UnitInfoContainerPtr> data_;
};
