// uses-cert: stamp-file GOLD FB99-892F-CB64-789E
/// @file
/// Host tests of the peripherals added to the boot self-test, judged by the
/// real confirm policy.

#include <gtest/gtest.h>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "confirm_cycle_rig.hpp"
#include "instant_at.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"
#include "self_test_fixtures.hpp"

namespace {

using diag::Outcome;
using diag_test::CycleRig;
using diag_test::FakeSelfTest;
using diag_test::kHalfMs;
using diag_test::kStartMs;
using diag_test::kWindowMs;
using diag_test::Link;
using diag_test::Trouble;

/// Everything the owner and the analog domain can give: the full hour, the
/// consent and the recorded stable boot.
constexpr boot::ConfirmEvidence kFullEvidence{boot::kConfirmAnalogWindow,
                                              boot::ConfirmConsent::Granted,
                                              boot::ConsentScope::Trial,
                                              boot::StableWrite::Recorded};

constexpr auto kTroubles =
    std::to_array({Trouble::Failed, Trouble::NotRun, Trouble::Stale});

/// The checks of the boot self-test, without the peripherals.
constexpr auto kBootChecks = std::to_array(
    {boot::CheckId::Nvs, boot::CheckId::Wifi, boot::CheckId::HttpLoopback,
     boot::CheckId::TaskHeartbeat, boot::CheckId::GuardWrite,
     boot::CheckId::SafeSlotPresent});

/// What the product policy decides on a healthy, mature board.
// uses-cert: stamp GOLD 6C9D-AC5D-6975-CBFE
boot::ConfirmDecision decisionFor(const diag::DiagRegistry& registry)
{
    FakeSelfTest inner;
    const diag::SelfTestWithPeripherals source{inner, registry};
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::HealthSnapshot mature{
        .uptime = test_time::at(kWindowMs),
        .wifiConnected = true,
        .httpResponding = true,
        .taskStuck = false,
        .historyWrite = boot::HistoryHealth::Ok};
    return policy.evaluate(mature, source.report(), kFullEvidence);
}

}  // namespace

// uses-cert: stamp GOLD 8740-388F-EABC-4060
TEST(SelfTestWithPeripherals, EmptyRegistryIsNeverConfirmed)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    EXPECT_EQ(decisionFor(registry), boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD 980A-FED1-E314-6A37
TEST(SelfTestWithPeripherals, OneMissingCheckIsNotConfirmed)
{
    const diag_test::FilledRegistry filled{0};
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Reject);
}

/// A failed peripheral waits and does not reject.
// uses-cert: stamp GOLD FA2B-7272-76AB-0400
TEST(SelfTestWithPeripherals, AFailedPeripheralHoldsTheConfirm)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::Failed;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B37B-3C96-DB2D-5984
TEST(SelfTestWithPeripherals, AllPassedIsConfirmed)
{
    const diag_test::FilledRegistry filled;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD E1EA-44F0-46D7-EEA9
TEST(SelfTestWithPeripherals, OutcomesMapToConfirmResults)
{
    constexpr auto kAll = diag::Registrations::AllAccepted;
    constexpr auto kFull = diag::Coverage::Complete;
    EXPECT_EQ(diag::confirmResultOf(Outcome::Passed, kAll, kFull),
              boot::CheckResult::Passed);
    EXPECT_EQ(diag::confirmResultOf(Outcome::NotRun, kAll, kFull),
              boot::CheckResult::NotRun);
    EXPECT_EQ(diag::confirmResultOf(Outcome::Failed, kAll, kFull),
              boot::CheckResult::NotRun);
}

// uses-cert: stamp GOLD 2EB0-340C-5BCA-0020
TEST(SelfTestWithPeripherals, ARefusedRegistrationIsToldAsFailed)
{
    for (const auto outcome :
         {Outcome::Passed, Outcome::NotRun, Outcome::Failed}) {
        EXPECT_EQ(diag::confirmResultOf(outcome,
                                        diag::Registrations::Refused,
                                        diag::Coverage::Complete),
                  boot::CheckResult::Failed);
    }
}

// uses-cert: stamp GOLD B5A0-19A4-8BED-C106
TEST(SelfTestWithPeripherals, KeepsTheInnerChecksAndLeavesTheSource)
{
    FakeSelfTest inner;
    inner.stored.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    const diag_test::FilledRegistry filled;
    const diag::SelfTestWithPeripherals source{inner, filled.registry};
    EXPECT_EQ(source.report().result(boot::CheckId::Wifi),
              boot::CheckResult::Failed);
    EXPECT_EQ(inner.stored.result(boot::CheckId::Peripherals),
              boot::CheckResult::NotRun);
    EXPECT_EQ(inner.rechecks, 0);
}

// uses-cert: stamp GOLD BA4D-7E0E-172D-C11A
TEST(SelfTestWithPeripherals, RecheckGoesToTheInnerSource)
{
    FakeSelfTest inner;
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    diag::SelfTestWithPeripherals source{inner, registry};
    source.recheck();
    EXPECT_EQ(inner.rechecks, 1);
}

// uses-cert: stamp GOLD C1DB-8B84-68AD-E421
TEST(SelfTestWithPeripherals, ARefusedRegistrationRejectsTheImage)
{
    diag_test::FilledRegistry filled;
    const diag_test::FakeCheck other;
    ASSERT_FALSE(filled.registry.add(diag::PeripheralCheck::Dsp, other));
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD D1DF-C23F-6E5A-700C
TEST(SelfTestWithPeripherals, AStalePassIsNotConfirmed)
{
    diag_test::FilledRegistry filled;
    filled.clock.uptime = static_cast<std::uint32_t>(
        kWindowMs.value());
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Wait);
}

/// NotRun has no deadline: the policy keeps waiting, it does not reject. The
/// limit is the next reset, which goes back to the previous image.
// uses-cert: stamp GOLD 2CC7-6125-4565-CADB
TEST(SelfTestWithPeripherals, NotRunStillWaitsAfterThreeWindows)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::NotRun;
    FakeSelfTest inner;
    const diag::SelfTestWithPeripherals source{inner, filled.registry};
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::HealthSnapshot old{
        .uptime = test_time::at(core::Delay<core::ms>{
            diag_test::kWindowsWaited * kWindowMs.value()}),
        .wifiConnected = true,
        .httpResponding = true,
        .taskStuck = false,
        .historyWrite = boot::HistoryHealth::Ok};
    EXPECT_EQ(policy.evaluate(old, source.report(), kFullEvidence),
              boot::ConfirmDecision::Wait);
}

/// U7 is only informative: an image is confirmed without its pass.
// uses-cert: stamp GOLD DD38-F676-0C70-7D92
TEST(SelfTestWithPeripherals, AnUnreadU7DoesNotHoldTheConfirm)
{
    diag_test::FilledRegistry filled;
    filled.checks[diag_test::kU7At].outcome = Outcome::NotRun;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Confirm);
}

/// A failed U7 is reported by diag and leaves the confirm alone.
// uses-cert: stamp GOLD AB1B-8A1F-16D5-E99A
TEST(SelfTestWithPeripherals, AFailedU7DoesNotHoldTheConfirm)
{
    diag_test::FilledRegistry filled;
    filled.checks[diag_test::kU7At].outcome = Outcome::Failed;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Confirm);
}

/// Every other check, failed alone, keeps the image unconfirmed.
// uses-cert: stamp GOLD 2705-FF04-5AAB-FB8A
TEST(SelfTestWithPeripherals, AnyOtherFailedCheckIsNotConfirmed)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        if (at == diag_test::kU7At) {
            continue;
        }
        diag_test::FilledRegistry filled;
        filled.checks[at].outcome = Outcome::Failed;
        EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Wait)
            << diag::kPeripheralCheckNames[at];
    }
}

/// A check that fails, does not run or goes stale in the hour drops the
/// count: nothing is confirmed when the first hour would have ended.
// uses-cert: stamp GOLD 0614-2C6A-8F35-E11B
TEST(SelfTestWithPeripherals, ATroubleInTheHourDropsTheCount)
{
    for (const auto trouble : kTroubles) {
        CycleRig rig;
        rig.stepAt(kStartMs);
        rig.spoil(trouble);
        rig.stepAt(kHalfMs);
        EXPECT_EQ(rig.shownAt(kHalfMs).value(), 0);
        rig.mend();
        rig.stepAt(kHalfMs + boot::kConfirmPoll);
        rig.stepAt(kWindowMs);
        EXPECT_EQ(rig.confirms(), 0U);
        EXPECT_EQ(rig.rejects(), 0U);
    }
}

/// After the trouble a whole new hour, counted from the pass, confirms.
// uses-cert: stamp GOLD 9348-B6B4-1919-724D
TEST(SelfTestWithPeripherals, AfterATroubleOnlyAWholeNewHourConfirms)
{
    for (const auto trouble : kTroubles) {
        CycleRig rig;
        rig.stepAt(kStartMs);
        rig.spoil(trouble);
        rig.stepAt(kHalfMs);
        rig.mend();
        const auto back = kHalfMs + boot::kConfirmPoll;
        rig.stepAt(back);
        rig.stepAt(back + kWindowMs - boot::kConfirmPoll);
        EXPECT_EQ(rig.confirms(), 0U);
        rig.stepAt(back + kWindowMs);
        EXPECT_EQ(rig.confirms(), 1U);
    }
}

/// A module that answers late at the start blocks nothing: the hour begins
/// at the first instant with everything passed.
// uses-cert: stamp GOLD 5F5B-A2C0-312A-4999
TEST(SelfTestWithPeripherals, ALateModuleIsConfirmedAnHourAfterItPasses)
{
    for (const auto trouble : {Trouble::Failed, Trouble::NotRun}) {
        CycleRig rig;
        rig.spoil(trouble);
        rig.stepAt(kStartMs);
        rig.stepAt(boot::kConfirmPoll);
        rig.mend();
        const auto green = boot::kRecheckPeriod;
        rig.stepAt(green);
        rig.stepAt(kWindowMs);
        EXPECT_EQ(rig.confirms(), 0U);
        rig.stepAt(green + kWindowMs);
        EXPECT_EQ(rig.confirms(), 1U);
    }
}

/// A peripheral that stays failed for hours is waited for: no rejection.
// uses-cert: stamp GOLD 1701-8BB3-3555-CD79
TEST(SelfTestWithPeripherals, AFailedPeripheralNeverRejects)
{
    CycleRig rig;
    rig.spoil(Trouble::Failed);
    for (const auto now : {kStartMs, kHalfMs, kWindowMs, kWindowMs * 2}) {
        rig.stepAt(now);
    }
    EXPECT_EQ(rig.confirms(), 0U);
    EXPECT_EQ(rig.rejects(), 0U);
}

/// The informative U7 leaves the count alone.
// uses-cert: stamp GOLD ACAB-B437-772B-CAB5
TEST(SelfTestWithPeripherals, AFailedU7DoesNotDropTheCount)
{
    CycleRig rig;
    rig.stepAt(kStartMs);
    rig.filled.checks[diag_test::kU7At].outcome = Outcome::Failed;
    rig.stepAt(kHalfMs);
    rig.stepAt(kWindowMs);
    EXPECT_EQ(rig.confirms(), 1U);
}

// uses-cert: stamp GOLD 3B65-C857-4A0C-8D5F
TEST(SelfTestWithPeripherals, AMissingCheckIsToldAsFailed)
{
    for (const auto outcome :
         {Outcome::Passed, Outcome::NotRun, Outcome::Failed}) {
        EXPECT_EQ(diag::confirmResultOf(outcome,
                                        diag::Registrations::AllAccepted,
                                        diag::Coverage::Missing),
                  boot::CheckResult::Failed);
    }
}

/// Every expected Required check left unregistered rejects the image.
// uses-cert: stamp GOLD DA3B-A6E9-78DE-B8F6
TEST(SelfTestWithPeripherals, AnyUnregisteredRequiredCheckRejects)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        if (at == diag_test::kU7At) {
            continue;
        }
        const diag_test::FilledRegistry filled{at};
        EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Reject)
            << diag::kPeripheralCheckNames[at];
    }
}

// uses-cert: stamp GOLD DCAD-3629-181C-311D
TEST(SelfTestWithPeripherals, AnUnregisteredU7DoesNotReject)
{
    const diag_test::FilledRegistry filled{diag_test::kU7At};
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Confirm);
}

/// Without a battery its two checks are not expected, registered or not.
// uses-cert: stamp GOLD 9169-8221-0EE3-D073
TEST(SelfTestWithPeripherals, AnUnexpectedCheckIsNotMissing)
{
    const diag_test::FilledRegistry filled{
        static_cast<std::size_t>(diag::PeripheralCheck::Gauge),
        power::BatteryFitted::No};
    EXPECT_EQ(filled.registry.coverage(), diag::Coverage::Complete);
}

/// End to end: the real cycle rejects an image that left a check out.
// uses-cert: stamp GOLD AAB0-1588-4FA7-D8B1
TEST(SelfTestWithPeripherals, TheCycleRejectsAnUnregisteredCheck)
{
    CycleRig rig{0};
    rig.stepAt(kWindowMs);
    EXPECT_EQ(rig.board.log.countOf("control.reject"), 1U);
    EXPECT_EQ(rig.board.log.countOf("control.confirm"), 0U);
}

/// End to end: on a confirmed image the same hole is only told.
// uses-cert: stamp GOLD E4BE-D5E6-848F-800A
TEST(SelfTestWithPeripherals, AConfirmedImageWithAnUnregisteredCheckStays)
{
    CycleRig rig{0};
    rig.board.conditions.image.setState(boot::BootImageState::Valid);
    rig.stepAt(kStartMs);
    rig.stepAt(kWindowMs);
    EXPECT_EQ(rig.rejects(), 0U);
    EXPECT_EQ(rig.confirms(), 0U);
    EXPECT_EQ(rig.board.conditions.progress.fault(),
              boot::ConfirmFault::MissingRequired);
}

/// A Wi-Fi outage in the middle of the hour drops nothing: the first hour
/// still confirms.
// uses-cert: stamp GOLD 4F30-5D09-B3A4-96A3
TEST(SelfTestWithPeripherals, AWifiOutageInTheHourKeepsTheCount)
{
    CycleRig rig;
    rig.stepAt(kStartMs);
    rig.setWifi(Link::Down);
    const auto back = kHalfMs + diag_test::kWifiOutage;
    for (auto now = kHalfMs; now < back; now = now + boot::kConfirmPoll) {
        rig.stepAt(now);
    }
    EXPECT_EQ(core::convertTo<core::ms>(rig.shownAt(back)), back);
    rig.setWifi(Link::Up);
    rig.stepAt(back);
    rig.stepAt(kWindowMs - boot::kConfirmPoll);
    EXPECT_EQ(rig.confirms(), 0U);
    rig.stepAt(kWindowMs);
    EXPECT_EQ(rig.confirms(), 1U);
}

/// With the Wi-Fi down when the hour ends nothing is confirmed until it is
/// back, and no new hour is asked.
// uses-cert: stamp GOLD E172-E59D-46C4-EC09
TEST(SelfTestWithPeripherals, WithoutWifiAtTheEndOfTheHourItWaitsForIt)
{
    CycleRig rig;
    rig.stepAt(kStartMs);
    rig.setWifi(Link::Down);
    rig.stepAt(kWindowMs - diag_test::kWifiOutage);
    rig.stepAt(kWindowMs);
    EXPECT_EQ(rig.confirms(), 0U);
    EXPECT_EQ(rig.rejects(), 0U);
    rig.setWifi(Link::Up);
    rig.stepAt(kWindowMs + boot::kConfirmPoll);
    EXPECT_EQ(rig.confirms(), 1U);
}

/// A boot check that has not run when the hour ends holds the confirm until
/// it passes, without a new hour.
// uses-cert: stamp GOLD EF79-EDF8-2284-EFBA
TEST(SelfTestWithPeripherals, ABootCheckNotRunHoldsTheConfirmNotTheHour)
{
    for (const auto check : kBootChecks) {
        CycleRig rig;
        rig.stepAt(kStartMs);
        rig.inner.stored.record(check, boot::CheckResult::NotRun);
        rig.stepAt(kWindowMs);
        EXPECT_EQ(rig.confirms(), 0U);
        EXPECT_EQ(rig.rejects(), 0U);
        rig.inner.stored.record(check, boot::CheckResult::Passed);
        rig.stepAt(kWindowMs + boot::kConfirmPoll);
        EXPECT_EQ(rig.confirms(), 1U);
    }
}
