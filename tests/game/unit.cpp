#include "../../src/game/unit.h"

#include "vu/log/Logger.h"

#include "gtest/gtest.h"
#include <algorithm>
#include <gtest/gtest.h>

namespace {
/** just takes the beating */
class DummyUnit : Unit {};
} // namespace
namespace {
class UnitTestFixture
    : public ::testing::TestWithParam<std::function<ptr<Unit>()>> {
	ptr<Unit> unit_ = GetParam()();

protected:
	Unit* unit = unit_.get();
};

} // namespace
TEST_P(UnitTestFixture, UnitShouldHaveAttack) {
	auto actions = unit->actions();
	EXPECT_TRUE(
	    std::find_if(actions.begin(), actions.end(), [](Action* action) {
		    return action->details.index() == int(ActionType::ATTACK);
	    }) != actions.end());
}
TEST_P(UnitTestFixture, UnitShouldHaveMove) {
	ASSERT_NE(unit->actions().begin(), unit->actions().end());
	ASSERT_NE(unit->actions().size(), 0);
	EXPECT_TRUE(std::find_if(unit->actions().begin(), unit->actions().end(),
	                         [](Action* action) {
		                         return action->details.index() ==
		                                int(ActionType::MOVE);
	                         }) != unit->actions().end());
}

INSTANTIATE_TEST_SUITE_P(UnitTests,
                         UnitTestFixture,
                         ::testing::Values(makeMilitia,
                                           makeInfantryMelee,
                                           makeInfantryArchers,
                                           makeInfantryPikes,
                                           makeInfantryManAtArms,
                                           makeHorseMelee,
                                           makeHorseArchers,
                                           makeHorseManAtArms));
