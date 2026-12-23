// uses-cert: stamp-file GOLD 54AA-5AF3-1E62-1612
/// @file
/// Host tests of the checks expected at one start.

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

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

/// The checks of this start that hold the confirm back, in list order.
// uses-cert: stamp GOLD FB4F-BB5D-0186-D998
std::vector<PeripheralCheck> blockingChecks(BatteryFitted fitted)
{
    const auto expected =
        diag::expectedChecks(fitted, diag::FilesystemPart::Composed);
    std::vector<PeripheralCheck> blocking;
    std::ranges::copy_if(diag::kExpectedChecks,
                         std::back_inserter(blocking), [&](auto check) {
                             return expected.blocksConfirm(check);
                         });
    return blocking;
}

}  // namespace

// uses-cert: stamp GOLD 8647-37A1-6749-D437
TEST(ExpectedChecks, WithABatteryEveryCheckIsExpected)
{
    const auto expected = diag_test::allExpected();
    EXPECT_EQ(expected.count(), diag::kPeripheralCheckCount);
    for (const auto check : diag::kExpectedChecks) {
        EXPECT_TRUE(expected.contains(check));
    }
}

// uses-cert: stamp GOLD B17F-2EE2-1B83-1808
TEST(ExpectedChecks, WithoutABatteryOnlyTheBatteryChecksLeave)
{
    const auto expected = diag::expectedChecks(
        BatteryFitted::No, diag::FilesystemPart::Composed);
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

/// With and without a battery, every required check holds the summary back.
// uses-cert: stamp GOLD 96F3-771B-DE6F-A384
TEST(ExpectedRegistry, EveryExpectedCheckStillBlocks)
{
    for (const auto battery : {BatteryFitted::No, BatteryFitted::Yes}) {
        for (const auto check : diag::kExpectedChecks) {
            diag_test::FilledRegistry filled{
                static_cast<std::size_t>(check), battery};
            const bool blocks = filled.registry.expects(check) &&
                                check != PeripheralCheck::FlashU7;
            EXPECT_EQ(filled.registry.summary(),
                      blocks ? Outcome::NotRun : Outcome::Passed);
        }
    }
}

/// The required checks, written out: a check cannot stop blocking, nor U7
/// start to, without this list changing.
// uses-cert: stamp GOLD 9AAB-23D1-951B-8BFF
TEST(ExpectedChecks, TheRequiredChecksAreExactlyThese)
{
    using enum PeripheralCheck;
    EXPECT_EQ(blockingChecks(BatteryFitted::Yes),
              (std::vector<PeripheralCheck>{
                  Charger, Gauge, FlashU3, Eui64, Dsp, Radio, Bt,
                  Si4684Store, AnalogGate, Battery,
                  Filesystem}));
    EXPECT_EQ(blockingChecks(BatteryFitted::No),
              (std::vector<PeripheralCheck>{Charger, FlashU3, Eui64, Dsp,
                                            Radio, Bt, Si4684Store,
                                            AnalogGate, Filesystem}));
}

/// U7 stays expected, so it is still read and reported.
// uses-cert: stamp GOLD E19D-5528-5E56-FA16
TEST(ExpectedChecks, OnlyFlashU7IsInformative)
{
    const auto expected = diag_test::allExpected();
    for (const auto check : diag::kExpectedChecks) {
        EXPECT_EQ(expected.roleOf(check),
                  check == PeripheralCheck::FlashU7
                      ? diag::CheckRole::Informative
                      : diag::CheckRole::Required);
    }
    EXPECT_TRUE(expected.contains(PeripheralCheck::FlashU7));
}

/// An image without the filesystem waits for no check of it and lists none.
// uses-cert: stamp GOLD B3B8-CD62-99F7-54A5
TEST(ExpectedChecks, WithoutTheFilesystemOnlyItsCheckLeaves)
{
    for (const auto battery : {BatteryFitted::No, BatteryFitted::Yes}) {
        const auto with = diag::expectedChecks(
            battery, diag::FilesystemPart::Composed);
        const auto without = diag::expectedChecks(
            battery, diag::FilesystemPart::NotComposed);
        EXPECT_TRUE(with.blocksConfirm(PeripheralCheck::Filesystem));
        EXPECT_FALSE(without.contains(PeripheralCheck::Filesystem));
        EXPECT_EQ(without.count() + 1, with.count());
    }
}
