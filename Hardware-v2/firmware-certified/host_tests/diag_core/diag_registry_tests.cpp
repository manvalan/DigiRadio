// uses-cert: stamp-file GOLD D6F9-BF77-F63D-45A8
/// @file
/// Host tests of the registry of the peripheral checks.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "diag/diag_registry.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"

namespace {

using diag::Outcome;
using diag::PeripheralCheck;

}  // namespace

// uses-cert: stamp GOLD 3A17-50F3-DD94-0C48
TEST(DiagRegistry, EmptyRegistryHasNotRun)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    EXPECT_EQ(registry.summary(), Outcome::NotRun);
}

// uses-cert: stamp GOLD 7CD2-703F-5CD9-41F3
TEST(DiagRegistry, UnregisteredCheckReadsAsNotRegistered)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    const auto reading = registry.reading(PeripheralCheck::Gauge);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "not_registered");
}

// uses-cert: stamp GOLD 88F8-3D86-5CE3-E6A8
TEST(DiagRegistry, AllPassedIsPassed)
{
    const diag_test::FilledRegistry filled;
    EXPECT_EQ(filled.registry.summary(), Outcome::Passed);
}

// uses-cert: stamp GOLD 8F2C-9695-0031-D2A4
TEST(DiagRegistry, AnyOneMissingCheckIsNotRun)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        const diag_test::FilledRegistry filled{at};
        EXPECT_EQ(filled.registry.summary(),
                  at == diag_test::kU7At ? Outcome::Passed
                                         : Outcome::NotRun);
    }
}

// uses-cert: stamp GOLD 992A-C0D7-D0AF-F566
TEST(DiagRegistry, AnyOneFailedCheckIsFailed)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        diag_test::FilledRegistry filled;
        filled.checks[at].outcome = Outcome::Failed;
        EXPECT_EQ(filled.registry.summary(),
                  at == diag_test::kU7At ? Outcome::Passed
                                         : Outcome::Failed);
    }
}

// uses-cert: stamp GOLD B544-CECF-E4E8-34B6
TEST(DiagRegistry, FailedWinsOverNotRun)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::NotRun;
    filled.checks.back().outcome = Outcome::Failed;
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD 0394-3B6E-B292-5B84
TEST(DiagRegistry, SummaryReadsEachCheckOnce)
{
    const diag_test::FilledRegistry filled;
    static_cast<void>(filled.registry.summary());
    for (std::size_t at = 0; at < filled.checks.size(); ++at) {
        EXPECT_EQ(filled.checks[at].count.reads,
                  at == diag_test::kU7At ? 0 : 1);
    }
}

// uses-cert: stamp GOLD 97A0-C611-A1B9-783E
TEST(DiagRegistry, DuplicateIsRefusedAndTheFirstIsKept)
{
    diag_test::FilledRegistry filled;
    diag_test::FakeCheck other;
    other.outcome = Outcome::Failed;
    const auto added = filled.registry.add(PeripheralCheck::Charger, other);
    ASSERT_FALSE(added.has_value());
    EXPECT_EQ(added.error(), platform::PlatformError::BadArgument);
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::Charger).outcome,
              Outcome::Passed);
}

// uses-cert: stamp GOLD 56B1-910E-4534-3814
TEST(DiagRegistry, IdOutsideTheListIsRefused)
{
    const diag_test::FakeClock clock;
    diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    const diag_test::FakeCheck check;
    const auto outside =
        static_cast<PeripheralCheck>(diag::kPeripheralCheckCount);
    const auto added = registry.add(outside, check);
    ASSERT_FALSE(added.has_value());
    EXPECT_EQ(added.error(), platform::PlatformError::BadArgument);
    EXPECT_EQ(registry.reading(outside).outcome, Outcome::NotRun);
    EXPECT_EQ(check.count.reads, 0);
    EXPECT_EQ(registry.registrations(), diag::Registrations::Refused);
    EXPECT_EQ(registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD CD9A-E9B7-21B8-A2FC
TEST(DiagRegistry, DuplicateMakesTheSummaryFailedWithAllChecksPassing)
{
    diag_test::FilledRegistry filled;
    EXPECT_EQ(filled.registry.registrations(),
              diag::Registrations::AllAccepted);
    const diag_test::FakeCheck other;
    ASSERT_FALSE(filled.registry.add(PeripheralCheck::Charger, other));
    EXPECT_EQ(filled.registry.registrations(), diag::Registrations::Refused);
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD B014-D604-64D8-3715
TEST(DiagRegistryAge, APassCountsUpToItsMaximumAgeAndNotBeyond)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        if (diag_test::kSheetAgesMs[at] == diag_test::kNeverExpiresMs) {
            continue;
        }
        diag_test::FilledRegistry filled;
        const auto check = diag::kExpectedChecks[at];
        filled.clock.uptime = diag_test::kSheetAgesMs[at];
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::Passed);
        filled.clock.uptime = diag_test::kSheetAgesMs[at] + 1;
        const auto stale = filled.registry.reading(check);
        EXPECT_EQ(stale.outcome, Outcome::NotRun);
        EXPECT_STREQ(stale.detail.data(), "stale");
    }
}

/// The passes done once per start, the analog gate and the factory
/// identifier, still count when the hour of the trial is over.
// uses-cert: stamp GOLD 0BF0-5D31-C6FD-5884
TEST(DiagRegistryAge, APassThatNeverExpiresCountsAfterTheHourOfTheTrial)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        if (diag_test::kSheetAgesMs[at] != diag_test::kNeverExpiresMs) {
            continue;
        }
        diag_test::FilledRegistry filled;
        filled.clock.uptime = diag_test::kSixtyOneMinutesMs;
        const auto check = diag::kExpectedChecks[at];
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::Passed);
    }
}

/// A pass of the services loop held for its call bound leaves the power
/// readings fresh: the hour of the trial goes on.
// uses-cert: stamp GOLD C799-8F0F-3F6B-C161
TEST(DiagRegistryAge, AHeldServicesLoopDoesNotExpireThePowerChecks)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = diag_test::kHeldLoopAgeMs;
    for (const auto check : diag_test::kPowerChecks) {
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::Passed);
    }
}

/// A loop held past the age of a power pass still drops it.
// uses-cert: stamp GOLD 5DEC-DC0E-97F4-B085
TEST(DiagRegistryAge, ALoopHeldPastTheirAgeExpiresThePowerChecks)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = diag::kPowerMaxAgeMs + 1;
    for (const auto check : diag_test::kPowerChecks) {
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::NotRun);
    }
}

// uses-cert: stamp GOLD DEBE-3775-3CFA-6E10
TEST(DiagRegistryAge, APassWithoutAnInstantIsNotAPass)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().takenAtMs.reset();
    const auto reading = filled.registry.reading(PeripheralCheck::Charger);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "no_time");
    EXPECT_EQ(filled.registry.summary(), Outcome::NotRun);
}

// uses-cert: stamp GOLD A78E-864D-DD06-9BE2
TEST(DiagRegistryAge, AnOldFailureStaysFailed)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::Failed;
    filled.clock.uptime = diag_test::kSheetAgesMs.front() + 1;
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::Charger).outcome,
              Outcome::Failed);
}

// uses-cert: stamp GOLD 9370-D214-9FE3-6C1B
TEST(DiagRegistryAge, AgeIsTheTimeSinceTheReadingAcrossTheClockWrap)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().takenAtMs = UINT32_MAX;
    filled.clock.uptime = diag_test::kAfterWrapMs;
    EXPECT_EQ(filled.registry.ageMs(PeripheralCheck::Charger), 
              diag_test::kAcrossWrapAgeMs);
    filled.checks.front().takenAtMs.reset();
    EXPECT_FALSE(filled.registry.ageMs(PeripheralCheck::Charger));
    const diag_test::FakeClock clock;
    const diag::DiagRegistry empty{clock, diag_test::allExpected()};
    EXPECT_FALSE(empty.ageMs(PeripheralCheck::Charger));
}

/// The clock is past 2^32 ms; the reading instants wrap, so the age must.
// uses-cert: stamp GOLD D23D-243E-6418-7619
TEST(DiagRegistryAge, AClockBeyondThirtyTwoBitsKeepsAFreshPassFresh)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().takenAtMs = 1;
    filled.clock.uptime =
        std::uint64_t{UINT32_MAX} + 1 + diag_test::kAfterWrapMs;
    EXPECT_EQ(filled.registry.ageMs(PeripheralCheck::Charger),
              diag_test::kAfterWrapMs - 1);
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::Charger).outcome,
              Outcome::Passed);
}

/// bootSafe() is done once, so its pass does not expire.
// uses-cert: stamp GOLD CBA5-A64F-ABCB-2D30
TEST(DiagRegistryAge, TheAnalogGatePassNeverExpires)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = UINT32_MAX;
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::AnalogGate).outcome,
              Outcome::Passed);
}
