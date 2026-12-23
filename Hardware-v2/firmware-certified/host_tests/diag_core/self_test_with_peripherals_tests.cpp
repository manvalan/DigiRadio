// uses-cert: stamp-file GOLD 3BC2-3E06-C799-5CCB
/// @file
/// Host tests of the peripherals added to the boot self-test, judged by the
/// real confirm policy.

#include <gtest/gtest.h>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/trial_snapshot.hpp"
#include "boot_core/fakes.hpp"
#include "boot_core/fakes_io.hpp"
#include "instant_at.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"
#include "self_test_fixtures.hpp"

namespace {

using diag::Outcome;

/// Everything the owner and the analog domain can give: the full hour, the
/// consent and the recorded stable boot.
constexpr boot::ConfirmEvidence kFullEvidence{boot::kConfirmAnalogWindow,
                                              boot::ConfirmConsent::Granted,
                                              boot::StableWrite::Recorded};

/// The confirm window as an uptime.
constexpr auto kWindowMs =
    core::convertTo<core::ms>(boot::kConfirmAnalogWindow);

/// The first instant of a cycle and one in the middle of the hour.
constexpr core::Delay<core::ms> kStartMs{0};
constexpr core::Delay<core::ms> kHalfMs{kWindowMs.value() / 2};

/// The ways a Required peripheral check can be other than passed and fresh.
enum class Trouble { Failed, NotRun, Stale };

constexpr auto kTroubles =
    std::to_array({Trouble::Failed, Trouble::NotRun, Trouble::Stale});

/// The chapter 1 self-test: its six checks pass, the peripherals are unset.
// uses-cert: stamp GOLD D0E3-14F9-0D83-7631
class FakeSelfTest final : public boot::ISelfTestSource {
public:
    /// Report the next read returns.
    boot::SelfTestReport stored = sixPassed();
    /// Number of rechecks so far.
    int rechecks = 0;

    // uses-cert: stamp GOLD 81EF-56A6-6A30-225F
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return stored;
    }

    // uses-cert: stamp GOLD 398D-DD69-DBC3-549B
    void recheck() override { ++rechecks; }

private:
    // uses-cert: stamp GOLD AF14-B184-B869-8A6F
    static boot::SelfTestReport sixPassed()
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
        return report;
    }
};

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

/// The fakes of the boot side the confirm cycle drives.
// uses-cert: stamp GOLD CE3E-713C-DD85-0BDD
struct BootSide {
    fakes::CallLog log;
    fakes::FakeHealthSource health;
    fakes::FakeBootControl control{log};
    fakes::FakeConfirmation conditions;
};

/// The real confirm cycle over the registry, on a board with the analog
/// domain on since the boot, the consent given and the link up.
// uses-cert: stamp GOLD 29A6-488D-175C-FFB2
struct CycleRig {
    // uses-cert: stamp GOLD 50EE-5234-B76C-626F
    explicit CycleRig(
        std::size_t skipped = diag::kPeripheralCheckCount)
        : filled{skipped}
    {
        board.conditions.stability.record(boot::StableWrite::Recorded);
        board.conditions.arrange(test_time::at(core::Delay<core::ms>{0}));
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{test_time::at(kWindowMs),
                                               true, true, false,
                                               boot::HistoryHealth::Ok};
        board.health.setReport(report);
    }

    // uses-cert: stamp GOLD D344-14E4-B685-DA82
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle.step(test_time::at(now)));
    }

    /// Makes the first check other than passed and fresh.
    // uses-cert: stamp GOLD D909-2C1F-54EA-7F17
    void spoil(Trouble trouble)
    {
        auto& check = filled.checks.front();
        if (trouble == Trouble::Failed) {
            check.outcome = Outcome::Failed;
        } else if (trouble == Trouble::NotRun) {
            check.outcome = Outcome::NotRun;
        } else {
            filled.clock.uptime =
                static_cast<std::uint64_t>(kHalfMs.value());
        }
    }

    /// Every check passed and fresh again.
    // uses-cert: stamp GOLD BBD9-6A45-8391-7657
    void mend()
    {
        filled.checks.front().outcome = Outcome::Passed;
        filled.clock.uptime = 0;
    }

    /// The hour the trial of the image shows at the instant.
    // uses-cert: stamp GOLD 3B31-4C9E-857B-8103
    [[nodiscard]] core::Delay<core::s> shownAt(
        core::Delay<core::ms> now) const
    {
        return boot::trialSnapshot(board.conditions.window,
                                   board.conditions.progress,
                                   test_time::at(now))
            .audio;
    }

    // uses-cert: stamp GOLD 6700-D461-9620-6D4C
    [[nodiscard]] std::size_t confirms() const
    {
        return board.log.countOf("control.confirm");
    }

    // uses-cert: stamp GOLD 9B62-6338-407F-D5A8
    [[nodiscard]] std::size_t rejects() const
    {
        return board.log.countOf("control.reject");
    }

    FakeSelfTest inner;
    diag_test::FilledRegistry filled;
    diag::SelfTestWithPeripherals source{inner, filled.registry};
    BootSide board;
    boot::ConfirmCycle cycle{
        boot::ConfirmSources{board.health, source, board.control,
                             board.conditions.conditions()},
        boot::kConfirmAnalogWindow};
};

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
