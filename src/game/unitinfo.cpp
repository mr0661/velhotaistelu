#include "unitinfo.h"

#include "board.h"
#include "vu/log/Logger.h"

#include <algorithm>
#include <cmath>
#include <fkyaml.hpp>
#include <fstream>
#include <nans/Engine.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vu/datatypes/EnumStringMapping.h>
#include <vu/datatypes/Vector.h>

struct UnitInfoContainerPtr {
	vu::Vector<std::filesystem::path> configPaths;
	std::map<std::string, UnitInfo> map;
};
VU_MAKE_NAMESPACED_ENUM_CLASS(
    RootField, , NAME, INFO, RACE, BASE, MOVE, ATTACK, RESOURCES);
VU_MAKE_NAMESPACED_ENUM_CLASS(MoveField, , INIT, SPEED, STRATEGY, COSTS);
VU_MAKE_NAMESPACED_ENUM_CLASS(MoveCostsField, , TYPE, AMOUNT);
VU_MAKE_NAMESPACED_ENUM_CLASS(AttackField, , INIT, SPEED, DAMAGE, RANGE, COSTS);
VU_MAKE_NAMESPACED_ENUM_CLASS(AttackCostsField, , TYPE, AMOUNT);
VU_MAKE_NAMESPACED_ENUM_CLASS(
    ResourcesField, , NAME, AMOUNT, REGEN_SPEED, REGEN_AMOUNT);

namespace {

template <auto e> std::string str() {
	std::string str = vu::enum_mapping::EnumMap<decltype(e)>::str(e);
	std::transform(str.begin(), str.end(), str.begin(),
	               vu::enum_mapping::EnumMap<decltype(e)>::tolow);
	return str;
}
std::string getField(const fkyaml::node& node, const std::string& field) {
	std::stringstream stream;
	stream << node[field];
	return stream.str();
}
void setField(auto& val, const fkyaml::node& node, const std::string& field) {
	if (node.contains(field)) {
		val = getField(node, field);
	}
}

template <typename T>
void processField(const nans::Engine& engine, const auto& node, T& baseNumber) {
	std::stringstream stream;
	stream << "auto x=" << (int)baseNumber << ";";
	stream << "return " << node << ";";
	baseNumber = engine.parseScript(stream.str())->call()->convert<T>();
}

void fillMap(std::map<std::string, UnitInfo>& map,
             const vu::Vector<std::filesystem::path>& configPaths) {
	// TODO: figure out if configPaths should be sorted based on dependensies
	auto engine = nans::Engine::make();
	for (const auto& path : configPaths) {
		std::ifstream f(path);
		auto node = fkyaml::node::deserialize(f);
		for (const auto& unit : node["units"]) {
			UnitInfo res = {};
			if (unit.contains(str<RootField::BASE>())) {
				res = map.at(getField(unit, str<RootField::BASE>()));
			}
			for (auto iter = unit.begin(); iter != unit.end(); ++iter) {
				auto key = iter.key().get_value<std::string>();
				const auto& val = iter.value();
				switch (RootFieldLabels::eic(key)) {
				case (RootField::BASE): {
					break; // Nothing to do, already handled if defined
				}
				case (RootField::INFO): {
					res.info = val.get_value<std::string>();
					break;
				}
				case (RootField::NAME): {
					res.name = val.get_value<std::string>();
					break;
				}
				case (RootField::RACE): {
					res.race = RaceLabels::eic(val.get_value<std::string>());
					break;
				}
				case (RootField::RESOURCES): {
					for (const auto& resource : val) {
						ResourceType idx = ResourceTypeLabels::eic(
						    getField(resource, str<ResourcesField::NAME>()));

						if (!ResourceTypeLabels::isValid(idx)) {
							throw std::logic_error(
							    "Incorrect " +
							    getField(resource,
							             str<ResourcesField::NAME>()));
						}
						for (auto iter2 = resource.begin();
						     iter2 != resource.end(); ++iter2) {
							ResourcesField resIdx = ResourcesFieldLabels::eic(
							    iter2.key().get_value<std::string>());
							const auto& resVal = iter2.value();
							switch (resIdx) {
							case (ResourcesField::NAME): {
								break; // Nothing to do, already handled if
								       // defined
							}
							case (ResourcesField::AMOUNT): {
								processField(*engine, resVal,
								             res.resources[idx].amount);
								break;
							}
							case (ResourcesField::REGEN_AMOUNT): {
								processField(*engine, resVal,
								             res.resources[idx].regenAmount);
								break;
							}
							case (ResourcesField::REGEN_SPEED): {
								processField(*engine, resVal,
								             res.resources[idx].regenSpeed);
								break;
							}
							default: {
								throw std::logic_error(
								    "Resources key not recognized: " +
								    iter2.key().get_value<std::string>());
							}
							}
						}
					}
					break;
				}
				case (RootField::ATTACK): {
					for (auto iter2 = val.begin(); iter2 != val.end();
					     ++iter2) {
						AttackField attackIdx = AttackFieldLabels::eic(
						    iter2.key().get_value<std::string>());
						const auto& resVal = iter2.value();
						switch (attackIdx) {
						case (AttackField::INIT): {
							processField(*engine, resVal, res.attack.init);
							break;
						}
						case (AttackField::SPEED): {
							processField(*engine, resVal, res.attack.speed);
							break;
						}
						case (AttackField::DAMAGE): {
							processField(*engine, resVal, res.attack.damage);
							break;
						}
						case (AttackField::RANGE): {
							processField(*engine, resVal, res.attack.range);
							break;
						}
						case (AttackField::COSTS): {
							for (const auto& cost : resVal) {
								ResourceType idx = ResourceTypeLabels::eic(
								    cost[str<AttackCostsField::TYPE>()]
								        .get_value<std::string>());
								processField(
								    *engine,
								    cost[str<AttackCostsField::AMOUNT>()],
								    res.attack.costs[idx]);
							}
							break;
						}
						default: {
							throw std::logic_error(
							    "Attack key not recognized: " +
							    iter2.key().get_value<std::string>());
						}
						}
					}
					break;
				}
				case (RootField::MOVE): {
					for (auto iter2 = val.begin(); iter2 != val.end();
					     ++iter2) {
						MoveField attackIdx = MoveFieldLabels::eic(
						    iter2.key().get_value<std::string>());
						const auto& resVal = iter2.value();
						switch (attackIdx) {
						case (MoveField::INIT): {
							processField(*engine, resVal, res.move.init);
							break;
						}
						case (MoveField::SPEED): {
							processField(*engine, resVal, res.move.speed);
							break;
						}
						case (MoveField::STRATEGY): {
							res.move.strategy = MovementStrategyLabels::eic(
							    resVal.get_value<std::string>());
							break;
						}
						case (MoveField::COSTS): {
							for (const auto& cost : resVal) {
								ResourceType idx = ResourceTypeLabels::eic(
								    cost[str<MoveCostsField::TYPE>()]
								        .get_value<std::string>());
								processField(
								    *engine,
								    cost[str<MoveCostsField::AMOUNT>()],
								    res.move.costs[idx]);
							}
							break;
						}
						default: {
							throw std::logic_error(
							    "Attack key not recognized: " +
							    iter2.key().get_value<std::string>());
						}
						}
					}
					break;
				}
				default: {
					throw std::logic_error("Units key not recognized: " + key);
				}
				}
			}
			map[res.name] = res;
		}
	}
}
} // namespace

UnitInfoContainer::UnitInfoContainer() : data_(new UnitInfoContainerPtr) {
}
UnitInfoContainer::~UnitInfoContainer() {
}
void UnitInfoContainer::addConfig(const std::filesystem::path& file) {
	data_->configPaths.emplace_back(file);
}
void UnitInfoContainer::parse() {
	fillMap(data_->map, data_->configPaths);
	data_->configPaths.clear();
}
const std::map<std::string, UnitInfo>& UnitInfoContainer::names() const {
	return data_->map;
}
