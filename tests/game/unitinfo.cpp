#include "../../src/game/unitinfo.h"

#include "vu/log/Logger.h"

#include "gtest/gtest.h"
#include <fkyaml.hpp>
#include <fstream>
#include <gtest/gtest.h>
#include <nans/Engine.h>
#include <sstream>

namespace {
static const std::filesystem::path testPath = TEST_DATA_DIR;
static const auto testConfig = testPath / "units.yaml";

const UnitInfo parent = {
    .name = "parent",
    .info = "baseInfo",
    .race = Race::HUMAN,
    .resources{
        UnitResource{.amount = 2},                                    // hp
        UnitResource{.amount = 1},                                    // units
        UnitResource{.amount = 3, .regenSpeed = 4, .regenAmount = 5}, // action
        UnitResource{.amount = 6, .regenSpeed = 7, .regenAmount = 8}, // stamina
        UnitResource{.amount = 9},                                    // morale
    },
    .attack{.init = 10,
            .speed = 11,
            .damage = 12,
            .range = 13,
            .costs{
                0,  // hp
                0,  // units
                15, // action
                14, // stamina
                0,  // morale
            }},
    .move{.init = 16,
          .speed = 17,
          .strategy = MovementStrategy::SEARCH,
          .costs{
              0,  // hp
              0,  // units
              19, // action
              18, // stamina
              0,  // morale
          }},
};

const UnitInfo child = {
    .name = "",
    .info = "",
    .race = Race::HUMAN,
    .resources{
        UnitResource{.amount = 21}, // hp
        UnitResource{.amount = 20}, // units
        UnitResource{
            .amount = 22, .regenSpeed = 23, .regenAmount = 24}, // actio
        UnitResource{
            .amount = 25, .regenSpeed = 26, .regenAmount = 27}, // stami
        UnitResource{.amount = 28},                             // moral
    },
    .attack{.init = 29,
            .speed = 30,
            .damage = 31,
            .range = 32,
            .costs{
                0,  // hp
                0,  // units
                34, // action
                33, // stamina
                0,  // morale
            }},
    .move{.init = 35,
          .speed = 36,
          .strategy = MovementStrategy::SEARCH,
          .costs{
              0,  // hp
              0,  // units
              38, // action
              37, // stamina
              0,  // morale
          }},
};

struct TestCase {
	UnitInfo target;
	std::string expectedName;
	vu::Vector<std::string> configFiles = {testConfig};
	friend void PrintTo(const TestCase& testCase, std::ostream* os) {
		*os << testCase.expectedName << "(" << testCase.configFiles.size()
		    << ")";
	}
};
class UnitInfoTest : public testing::TestWithParam<TestCase> {};
} // namespace

TEST_P(UnitInfoTest, shouldMatchExpected) {
	UnitInfo target = GetParam().target;
	std::string expectedName = GetParam().expectedName;
	vu::Vector<std::string> configFiles = GetParam().configFiles;

	UnitInfoContainer cont;
	for (const auto& file : configFiles) {
		cont.addConfig(testConfig);
	}
	cont.parse();

	const auto& result = cont.names().at(expectedName);
	EXPECT_EQ(target.race, result.race);
	EXPECT_EQ(target.resources[ResourceType::HP].amount,
	          result.resources[ResourceType::HP].amount);
	EXPECT_EQ(target.resources[ResourceType::ACTION].amount,
	          result.resources[ResourceType::ACTION].amount);
	EXPECT_EQ(target.resources[ResourceType::MORALE].amount,
	          result.resources[ResourceType::MORALE].amount);
	EXPECT_EQ(target.resources[ResourceType::STAMINA].amount,
	          result.resources[ResourceType::STAMINA].amount);
	EXPECT_EQ(target.resources[ResourceType::UNITS].amount,
	          result.resources[ResourceType::UNITS].amount);
	EXPECT_EQ(target.resources[ResourceType::HP].regenAmount,
	          result.resources[ResourceType::HP].regenAmount);
	EXPECT_EQ(target.resources[ResourceType::ACTION].regenAmount,
	          result.resources[ResourceType::ACTION].regenAmount);
	EXPECT_EQ(target.resources[ResourceType::MORALE].regenAmount,
	          result.resources[ResourceType::MORALE].regenAmount);
	EXPECT_EQ(target.resources[ResourceType::STAMINA].regenAmount,
	          result.resources[ResourceType::STAMINA].regenAmount);
	EXPECT_EQ(target.resources[ResourceType::UNITS].regenAmount,
	          result.resources[ResourceType::UNITS].regenAmount);
	EXPECT_EQ(target.resources[ResourceType::HP].regenSpeed,
	          result.resources[ResourceType::HP].regenSpeed);
	EXPECT_EQ(target.resources[ResourceType::ACTION].regenSpeed,
	          result.resources[ResourceType::ACTION].regenSpeed);
	EXPECT_EQ(target.resources[ResourceType::MORALE].regenSpeed,
	          result.resources[ResourceType::MORALE].regenSpeed);
	EXPECT_EQ(target.resources[ResourceType::STAMINA].regenSpeed,
	          result.resources[ResourceType::STAMINA].regenSpeed);
	EXPECT_EQ(target.resources[ResourceType::UNITS].regenSpeed,
	          result.resources[ResourceType::UNITS].regenSpeed);
	EXPECT_EQ(target.attack.init, result.attack.init);
	EXPECT_EQ(target.attack.speed, result.attack.speed);
	EXPECT_EQ(target.attack.damage, result.attack.damage);
	EXPECT_EQ(target.attack.costs, result.attack.costs);
	EXPECT_EQ(target.attack.range, result.attack.range);
	EXPECT_EQ(target.attack.costs[ResourceType::HP],
	          result.attack.costs[ResourceType::HP]);
	EXPECT_EQ(target.attack.costs[ResourceType::ACTION],
	          result.attack.costs[ResourceType::ACTION]);
	EXPECT_EQ(target.attack.costs[ResourceType::MORALE],
	          result.attack.costs[ResourceType::MORALE]);
	EXPECT_EQ(target.attack.costs[ResourceType::STAMINA],
	          result.attack.costs[ResourceType::STAMINA]);
	EXPECT_EQ(target.attack.costs[ResourceType::UNITS],
	          result.attack.costs[ResourceType::UNITS]);
	EXPECT_EQ(target.move.init, result.move.init);
	EXPECT_EQ(target.move.speed, result.move.speed);
	EXPECT_EQ(target.move.strategy, result.move.strategy);
}

INSTANTIATE_TEST_SUITE_P(
    UIT,
    UnitInfoTest,
    ::testing::Values(TestCase{.target = parent, .expectedName = "parent"},
                      TestCase{.target = child, .expectedName = "Replacer"},
                      TestCase{.target = child, .expectedName = "Adder"}));
