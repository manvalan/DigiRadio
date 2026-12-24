// uses-cert: stamp-file GOLD 5A8D-1B10-1D63-0380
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

// uses-cert: stamp GOLD B0DD-9793-E6B4-816A
TEST(DiagRegistry, EmptyRegistryHasNotRun)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    EXPECT_EQ(registry.summary(), Outcome::NotRun);
}

// uses-cert: stamp GOLD B09F-5602-E243-043D
TEST(DiagRegistry, UnregisteredCheckReadsAsNotRegistered)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    const auto reading = registry.reading(PeripheralCheck::Gauge);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "not_registered");
}

// uses-cert: stamp GOLD F430-B27C-1CA7-21E2
TEST(DiagRegistry, AllPassedIsPassed)
{
    const diag_test::FilledRegistry filled;
    EXPECT_EQ(filled.registry.summary(), Outcome::Passed);
}

// uses-cert: stamp GOLD 6347-A174-0BA0-8641
TEST(DiagRegistry, AnyOneMissingCheckIsNotRun)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        const diag_test::FilledRegistry filled{at};
        EXPECT_EQ(filled.registry.summary(),
                  at == diag_test::kU7At ? Outcome::Passed
                                         : Outcome::NotRun);
    }
}

// uses-cert: stamp GOLD 2E32-344B-9187-B798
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

// uses-cert: stamp GOLD 48BD-8DAE-2D37-7564
TEST(DiagRegistry, FailedWinsOverNotRun)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::NotRun;
    filled.checks.back().outcome = Outcome::Failed;
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD 3E8F-20A1-37D0-23E3
TEST(DiagRegistry, SummaryReadsEachCheckOnce)
{
    const diag_test::FilledRegistry filled;
    static_cast<void>(filled.registry.summary());
    for (std::size_t at = 0; at < filled.checks.size(); ++at) {
        EXPECT_EQ(filled.checks[at].count.reads,
                  at == diag_test::kU7At ? 0 : 1);
    }
}

// uses-cert: stamp GOLD 9A5D-9BCC-21C4-3125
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

// uses-cert: stamp GOLD 0294-11F6-B81D-1F95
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

// uses-cert: stamp GOLD A371-9173-7C18-B515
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

// uses-cert: stamp GOLD A50D-D57C-F027-0DE8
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
// uses-cert: stamp GOLD F8F7-4303-84C3-8C57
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
// uses-cert: stamp GOLD BAA1-6FE6-BE44-79C9
TEST(DiagRegistryAge, AHeldServicesLoopDoesNotExpireThePowerChecks)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = diag_test::kHeldLoopAgeMs;
    for (const auto check : diag_test::kPowerChecks) {
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::Passed);
    }
}

/// A loop held past the age of a power pass still drops it.
// uses-cert: stamp GOLD 9E40-CE8D-6E6B-F4DC
TEST(DiagRegistryAge, ALoopHeldPastTheirAgeExpiresThePowerChecks)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = diag::kPowerMaxAgeMs + 1;
    for (const auto check : diag_test::kPowerChecks) {
        EXPECT_EQ(filled.registry.reading(check).outcome, Outcome::NotRun);
    }
}

// uses-cert: stamp GOLD B109-AE0E-7061-19B1
TEST(DiagRegistryAge, APassWithoutAnInstantIsNotAPass)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().takenAtMs.reset();
    const auto reading = filled.registry.reading(PeripheralCheck::Charger);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "no_time");
    EXPECT_EQ(filled.registry.summary(), Outcome::NotRun);
}

// uses-cert: stamp GOLD E91D-F76F-0198-EA70
TEST(DiagRegistryAge, AnOldFailureStaysFailed)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::Failed;
    filled.clock.uptime = diag_test::kSheetAgesMs.front() + 1;
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::Charger).outcome,
              Outcome::Failed);
}

// uses-cert: stamp GOLD 1DCA-AA30-B473-2BD5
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
// uses-cert: stamp GOLD 4143-70B0-4C91-1B2E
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
// uses-cert: stamp GOLD 7262-001E-DEBF-3F95
TEST(DiagRegistryAge, TheAnalogGatePassNeverExpires)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = UINT32_MAX;
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::AnalogGate).outcome,
              Outcome::Passed);
}
