// uses-cert: stamp-file GOLD 6B7E-0334-4D31-3376
/// @file
/// Host tests of the checks expected at one start.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "diag/expected_checks.hpp"
#include "diag_api/peripheral_checks.hpp"
#include "diag_fakes.hpp"

namespace {

using diag::Outcome;
using diag::PeripheralCheck;
using power::BatteryFitted;

/// The checks that only a declared battery brings.
// uses-cert: stamp GOLD DC50-14B1-470D-6445
bool needsBattery(PeripheralCheck check)
{
    return check == PeripheralCheck::Gauge ||
           check == PeripheralCheck::Battery;
}

}  // namespace

// uses-cert: stamp GOLD 2FE9-2335-5A82-F93F
TEST(ExpectedChecks, WithABatteryEveryCheckIsExpected)
{
    const auto expected = diag::expectedChecks(BatteryFitted::Yes);
    EXPECT_EQ(expected.count(), diag::kPeripheralCheckCount);
    for (const auto check : diag::kExpectedChecks) {
        EXPECT_TRUE(expected.contains(check));
    }
}

// uses-cert: stamp GOLD BFD2-D3FA-0CD9-D027
TEST(ExpectedChecks, WithoutABatteryOnlyTheBatteryChecksLeave)
{
    const auto expected = diag::expectedChecks(BatteryFitted::No);
    for (const auto check : diag::kExpectedChecks) {
        EXPECT_EQ(expected.contains(check), !needsBattery(check));
    }
}

// uses-cert: stamp GOLD E821-AA88-A5E8-AA92
TEST(ExpectedChecks, AnIdOutsideTheListIsNotExpected)
{
    const auto outside =
        static_cast<PeripheralCheck>(diag::kPeripheralCheckCount);
    EXPECT_FALSE(diag_test::allExpected().contains(outside));
}

// uses-cert: stamp GOLD 2F6D-5739-BF3C-F66D
TEST(ExpectedRegistry, ANotExpectedCheckIsTakenButNeverReadNorListed)
{
    diag_test::FilledRegistry filled{diag::kPeripheralCheckCount,
                                     BatteryFitted::No};
    constexpr auto kGauge =
        static_cast<std::size_t>(PeripheralCheck::Gauge);
    filled.checks[kGauge].outcome = Outcome::Failed;
    EXPECT_EQ(filled.registry.registrations(),
              diag::Registrations::AllAccepted);
    EXPECT_FALSE(filled.registry.expects(PeripheralCheck::Gauge));
    EXPECT_EQ(filled.registry.summary(), Outcome::Passed);
    EXPECT_FALSE(filled.registry.ageMs(PeripheralCheck::Gauge));
    const auto reading = filled.registry.reading(PeripheralCheck::Gauge);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "not_expected");
    EXPECT_EQ(filled.checks[kGauge].count.reads, 0);
    const auto views = diag::peripheralChecks(filled.registry);
    EXPECT_TRUE(std::ranges::none_of(
        views, [](const auto& view) { return view.name == "gauge"; }));
}

/// With and without a battery, every expected check holds the summary back.
// uses-cert: stamp GOLD D247-8E23-DFCE-5751
TEST(ExpectedRegistry, EveryExpectedCheckStillBlocks)
{
    for (const auto battery : {BatteryFitted::No, BatteryFitted::Yes}) {
        for (const auto check : diag::kExpectedChecks) {
            diag_test::FilledRegistry filled{
                static_cast<std::size_t>(check), battery};
            const bool expected = filled.registry.expects(check);
            EXPECT_EQ(filled.registry.summary(),
                      expected ? Outcome::NotRun : Outcome::Passed);
        }
    }
}
