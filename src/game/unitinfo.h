#pragma once
#include "board.h"

#include <filesystem>
#include <vu/datatypes/Array.h>
#include <vu/datatypes/EnumStringMapping.h>

VU_MAKE_ENUM(Race, UNDEFINED, HUMAN);
VU_MAKE_ENUM(ResourceType, HP, UNITS, ACTION, STAMINA, MORALE, ARMOR, SIZE);
VU_MAKE_ENUM(
    SkillType, ATTACK_RANGED, ATTACK_MELEE, DEFENCE_RANGED, DEFENCE_MELEE, SIZE)

using Cost = int;
using Lvl = int;
struct UnitResource {
	int amount = 0;
	int regenSpeed = 0;
	int regenAmount = 0;
};

struct UnitAttack {
	int init = 0;
	int speed = 0;
	int damage = 0;
	int range = 0;
	vu::Array<Cost, ResourceType::SIZE> costs = {};
};

struct UnitMove {
	int init = 0;
	int speed = 0;
	MovementStrategy strategy = MovementStrategy::STAY;
	vu::Array<Cost, ResourceType::SIZE> costs = {};
};

struct UnitInfo {
	std::string name{};
	std::string info{};
	Race race{};
	vu::Array<UnitResource, ResourceType::SIZE> resources = {};
	vu::Array<Lvl, SkillType::SIZE> skills = {};
	UnitAttack attack{};
	UnitMove move{};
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
