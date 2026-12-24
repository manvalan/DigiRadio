// uses-cert: stamp-file GOLD 7C4F-D89A-A8C2-D90A
/// @file
/// Host tests of the stop of the charge at 95 % and of the charge shown.

#include <gtest/gtest.h>

#include <initializer_list>
#include <optional>

#include "battery_management_test_constants.hpp"
#include "power/charge_level.hpp"
#include "power/gauge_constants.hpp"
#include "power_chapter_test_constants.hpp"
#include "power/power_constants.hpp"
#include "power/charge_level_constants.hpp"

namespace {

using power::LevelVerdict;
using power::StateOfCharge;

/// The verdict after the readings, one a second from kStart.
// uses-cert: stamp GOLD 6A6F-CB94-7166-07C8
LevelVerdict after(
    std::initializer_list<std::optional<StateOfCharge>> charges)
{
    power::FullChargeRule rule;
    core::Instant<core::ms> now = power_test::kStart;
    for (const auto& charge : charges) {
        rule.observe(charge, now);
        now = now + power::kPowerPoll;
    }
    return rule.verdict();
}

// uses-cert: stamp GOLD 1553-88E4-4C02-BF92
TEST(FullChargeRule, HoldsNothingWithoutAReading)
{
    EXPECT_EQ(after({}), LevelVerdict::Unknown);
    EXPECT_EQ(after({std::nullopt}), LevelVerdict::Unknown);
}

// uses-cert: stamp GOLD 6045-3414-FE4E-AD5E
TEST(FullChargeRule, StopsAtTheStopAndResumesBelowTheResume)
{
    const StateOfCharge stop{power_test::kStopCharge};
    const StateOfCharge belowStop{power_test::kBelowStopCharge};
    const StateOfCharge resume{power_test::kResumeCharge};
    const StateOfCharge belowResume{power_test::kBelowResumeCharge};
    EXPECT_EQ(after({belowStop}), LevelVerdict::Room);
    EXPECT_EQ(after({stop}), LevelVerdict::Full);
    EXPECT_EQ(after({stop, belowStop, resume}), LevelVerdict::Full);
    EXPECT_EQ(after({stop, resume, belowResume}), LevelVerdict::Room);
    EXPECT_EQ(after({stop, belowResume, belowStop}), LevelVerdict::Room);
}

// uses-cert: stamp GOLD 5E7D-E407-ECDF-C171
TEST(FullChargeRule, AMissingReadKeepsTheHoldUntilTheGaugeIsGone)
{
    power::FullChargeRule rule;
    rule.observe(StateOfCharge{power_test::kStopCharge}, power_test::kStart);
    rule.observe(std::nullopt, power_test::kStart + power::kPowerPoll);
    EXPECT_EQ(rule.verdict(), LevelVerdict::Full);
    rule.observe(std::nullopt, power_test::kStart + power::kPowerPoll +
                                   power::kChargeLevelSettle);
    EXPECT_EQ(rule.verdict(), LevelVerdict::Unknown);
}

// uses-cert: stamp GOLD 339B-0088-7B9C-73E2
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
