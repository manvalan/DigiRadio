// uses-cert: stamp-file GOLD D484-49A7-1A96-22F6
/// @file
/// Host tests of the confirm cycle: it confirms only after the stability
/// window with every check passed, and rejects at once on a fault.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 5DDB-8E3C-0D33-982D
boot::HealthReport healthAt(core::Delay<core::ms> uptime)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(uptime), true, true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.slot.index = boot::SlotNumber{0};
    report.slot.content = boot::SlotContent::Production;
    return report;
}

}  // namespace

/// Fixture with every source of the cycle, and a healthy board.
// uses-cert: stamp GOLD C9FB-98B3-DB55-2D91
class ConfirmCycleTest : public ::testing::Test {
protected:
    /// Sets the health the sources report, at the given uptime.
    // uses-cert: stamp GOLD 314E-7B16-AA1B-1C16
    void setHealthy(core::Delay<core::ms> uptime)
    {
        health_.setReport(healthAt(uptime));
    }

    /// Sets a board whose Wi-Fi link is down, at the given uptime.
    // uses-cert: stamp GOLD 09D9-49FA-A808-6668
    void setWifiDown(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.wifiConnected = false;
        health_.setReport(report);
    }

    /// Sets a board with a supervised task that has stopped, at the uptime.
    // uses-cert: stamp GOLD 6819-93DB-454C-AA95
    void setTaskStuck(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.taskStuck = true;
        health_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD 3954-C043-6E61-92AA
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle().step(at(now)));
    }

    /// Cycle over the fixture's sources, with the approved window.
    // uses-cert: stamp GOLD C9F1-5D15-4C74-DA9A
    boot::ConfirmCycle& cycle()
    {
        return *cycle_;
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeResetHistory history_{log_};
    boot::BootLoopGuard guard_{history_, boot::kMaxAbnormalResets};
    std::optional<boot::ConfirmCycle> cycle_{
        std::in_place,
        boot::ConfirmSources{health_, selfTest_, control_, guard_},
        boot::kStabilityWindow};
};

/// Before the stability window nothing is confirmed or rejected.
// uses-cert: stamp GOLD 1BBC-853F-64C9-98F3
TEST_F(ConfirmCycleTest, BeforeTheWindowNothingHappens)
{
    setHealthy(boot::kStabilityWindow - core::Delay<core::ms>{1});
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot::kStabilityWindow - core::Delay<core::ms>{1});
    EXPECT_TRUE(log_.calls().empty());
}

/// At the window, with every check passed and the board healthy, the image
/// is confirmed and the guard counter is cleared.
// uses-cert: stamp GOLD 96CD-8E94-69F6-04AB
TEST_F(ConfirmCycleTest, HealthyBoardIsConfirmedAtTheWindow)
{
    setHealthy(boot::kStabilityWindow);
    selfTest_.setReport(fixtures::passedReport());
    history_.setAbnormalCount(2);
    stepAt(boot::kStabilityWindow);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
    EXPECT_EQ(history_.abnormalCount().value(), 0U);
}

/// A window shorter than the approved one is raised to it: the legacy
/// two-minute window confirms nothing.
// uses-cert: stamp GOLD 836C-7C74-3076-5516
TEST_F(ConfirmCycleTest, LegacyWindowIsRaisedToTheApprovedOne)
{
    setHealthy(boot_test::kLegacyStabilityWindow);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kLegacyStabilityWindow);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Without Wi-Fi the image is never confirmed, however long it runs.
// uses-cert: stamp GOLD A580-DA79-C2E3-251F
TEST_F(ConfirmCycleTest, WithoutWifiNothingIsConfirmed)
{
    setWifiDown(boot::kStabilityWindow);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot::kStabilityWindow);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A check that is not passed at the window blocks the confirmation: a
/// failed check rejects the image, a check that did not run waits.
// uses-cert: stamp GOLD D1D8-A34A-EB4E-3CE1
TEST_F(ConfirmCycleTest, EveryCheckMustPassBeforeConfirmation)
{
    for (const auto check : fixtures::kAllChecks) {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(check, boot::CheckResult::NotRun);
        selfTest_.setReport(report);
        setHealthy(boot::kStabilityWindow);
        stepAt(boot::kStabilityWindow);
    }
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A failed check rejects the image at once, even before the window.
// uses-cert: stamp GOLD F789-A63E-B7FF-9A0E
TEST_F(ConfirmCycleTest, FailedCheckRejectsAtOnce)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot::kStabilityWindow - core::Delay<core::ms>{1});
    stepAt(boot::kStabilityWindow - core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// A stuck task rejects the image.
// uses-cert: stamp GOLD E848-2AF2-215D-2F70
TEST_F(ConfirmCycleTest, StuckTaskRejectsTheImage)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot::kStabilityWindow);
    stepAt(boot::kStabilityWindow);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Once rejected, the cycle does not reject the same image again.
// uses-cert: stamp GOLD E9B8-A854-BBB7-6D1E
TEST_F(ConfirmCycleTest, RejectIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot::kStabilityWindow);
    stepAt(boot::kStabilityWindow);
    stepAt(boot::kStabilityWindow + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}

/// Once confirmed, the cycle does not confirm the image again.
// uses-cert: stamp GOLD 8440-3C20-A9E6-0850
TEST_F(ConfirmCycleTest, ConfirmIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot::kStabilityWindow);
    stepAt(boot::kStabilityWindow);
    stepAt(boot::kStabilityWindow + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A failed confirmation keeps the counter and is retried on the next step.
// uses-cert: stamp GOLD 436B-5CAF-9AE5-F122
TEST_F(ConfirmCycleTest, FailedConfirmIsRetriedAndKeepsTheCounter)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot::kStabilityWindow);
    history_.setAbnormalCount(2);
    control_.failConfirm();
    const auto first = cycle().step(at(boot::kStabilityWindow));
    EXPECT_FALSE(first.has_value());
    EXPECT_EQ(history_.abnormalCount().value(), 2U);
    stepAt(boot::kStabilityWindow + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.confirm"), 2U);
}

/// A failed rejection is reported and retried on the next step.
// uses-cert: stamp GOLD 6BA2-75D2-A2E0-08AE
TEST_F(ConfirmCycleTest, FailedRejectIsReportedAndRetried)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Nvs, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot::kStabilityWindow);
    control_.failReject();
    EXPECT_FALSE(cycle().step(at(boot::kStabilityWindow)).has_value());
    stepAt(boot::kStabilityWindow + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.reject"), 2U);
}

/// The checks are read again once per recheck period, not at every confirm
/// poll: a check that was NotRun before the window can change during it.
// uses-cert: stamp GOLD 9022-EE4E-8EE0-F9BB
TEST_F(ConfirmCycleTest, TheChecksAreRecheckedOncePerRecheckPeriod)
{
    setHealthy(core::Delay<core::ms>{0});
    const auto horizon =
        boot::kRecheckPeriod * boot_test::kRecheckedPeriods;
    for (core::Delay<core::ms> now{0}; now < horizon;
         now = now + boot::kConfirmPoll) {
        stepAt(now);
    }
    EXPECT_EQ(selfTest_.rechecks(), boot_test::kRecheckedPeriods);
}
