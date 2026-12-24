// uses-cert: stamp-file GOLD 17AE-9C4B-649C-F3A2
/// @file
/// Host tests of the stop of the charge at 95 % and of the charge shown.

#include <gtest/gtest.h>

#include <initializer_list>
#include <optional>

#include "battery_management_test_constants.hpp"
#include "power/charge_level.hpp"
#include "power/gauge_constants.hpp"

namespace {

using power::LevelVerdict;
using power::StateOfCharge;

/// The verdict after the readings, in order.
// uses-cert: stamp GOLD A725-D7D7-79F7-2F0A
LevelVerdict after(
    std::initializer_list<std::optional<StateOfCharge>> charges)
{
    power::FullChargeRule rule;
    for (const auto& charge : charges) {
        rule.observe(charge);
    }
    return rule.verdict();
}

// uses-cert: stamp GOLD 8050-86E8-EC7D-2105
TEST(FullChargeRule, HoldsNothingWithoutAReading)
{
    EXPECT_EQ(after({}), LevelVerdict::Unknown);
    EXPECT_EQ(after({std::nullopt}), LevelVerdict::Unknown);
}

// uses-cert: stamp GOLD 33D3-2EA7-C55E-6C71
TEST(FullChargeRule, StopsAtTheStopAndResumesBelowTheResume)
{
    const StateOfCharge stop{power_test::kStopCharge};
    const StateOfCharge between{power_test::kBetweenCharge};
    const StateOfCharge below{power_test::kBelowResumeCharge};
    EXPECT_EQ(after({between}), LevelVerdict::Room);
    EXPECT_EQ(after({stop}), LevelVerdict::Full);
    EXPECT_EQ(after({stop, between}), LevelVerdict::Full);
    EXPECT_EQ(after({stop, std::nullopt}), LevelVerdict::Full);
    EXPECT_EQ(after({stop, between, below}), LevelVerdict::Room);
}

// uses-cert: stamp GOLD 5241-AADA-6FF1-3474
TEST(ShownCharge, ScalesTheStopToAHundred)
{
    EXPECT_EQ(power::shownCharge(StateOfCharge{power_test::kHalfCharge})
                  .value(),
              power_test::kHalfShown);
    EXPECT_EQ(power::shownCharge(StateOfCharge{power_test::kStopCharge})
                  .value(),
              power::kFullCharge.value());
}

}  // namespace
