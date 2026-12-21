// uses-cert: stamp-file GOLD E32E-3563-204E-20F2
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

namespace {

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 98D3-1595-88C4-1AEE
boot::HealthReport healthAt(std::uint32_t uptimeMs)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{uptimeMs, true, true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.slot.index = 0;
    report.slot.content = boot::SlotContent::Production;
    return report;
}

}  // namespace

/// Fixture with every source of the cycle, and a healthy board.
// uses-cert: stamp GOLD 9201-2CB3-3AEE-ACEE
class ConfirmCycleTest : public ::testing::Test {
protected:
    /// Sets the health the sources report, at the given uptime.
    // uses-cert: stamp GOLD 702F-D440-BA42-4F4C
    void setHealthy(std::uint32_t uptimeMs)
    {
        health_.setReport(healthAt(uptimeMs));
    }

    /// Sets a board whose Wi-Fi link is down, at the given uptime.
    // uses-cert: stamp GOLD D355-995D-24DF-3E74
    void setWifiDown(std::uint32_t uptimeMs)
    {
        boot::HealthReport report = healthAt(uptimeMs);
        report.snapshot.wifiConnected = false;
        health_.setReport(report);
    }

    /// Sets a board with a supervised task that has stopped, at the uptime.
    // uses-cert: stamp GOLD C38F-D304-EDB5-0DB0
    void setTaskStuck(std::uint32_t uptimeMs)
    {
        boot::HealthReport report = healthAt(uptimeMs);
        report.snapshot.taskStuck = true;
        health_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD FAD7-B186-4580-63A5
    void stepAt(std::uint32_t nowMs)
    {
        static_cast<void>(cycle().step(nowMs));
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
        boot::kStabilityWindowMs};
};

/// Before the stability window nothing is confirmed or rejected.
// uses-cert: stamp GOLD FFD0-34D0-4C1E-185E
TEST_F(ConfirmCycleTest, BeforeTheWindowNothingHappens)
{
    setHealthy(boot::kStabilityWindowMs - 1);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot::kStabilityWindowMs - 1);
    EXPECT_TRUE(log_.calls().empty());
}

/// At the window, with every check passed and the board healthy, the image
/// is confirmed and the guard counter is cleared.
// uses-cert: stamp GOLD 3E1F-58A1-0B0F-79AC
TEST_F(ConfirmCycleTest, HealthyBoardIsConfirmedAtTheWindow)
{
    setHealthy(boot::kStabilityWindowMs);
    selfTest_.setReport(fixtures::passedReport());
    history_.setAbnormalCount(2);
    stepAt(boot::kStabilityWindowMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
    EXPECT_EQ(history_.abnormalCount().value(), 0U);
}

/// A window shorter than the approved one is raised to it: the legacy
/// two-minute window confirms nothing.
// uses-cert: stamp GOLD 1ED1-B4BE-5059-82A6
TEST_F(ConfirmCycleTest, LegacyWindowIsRaisedToTheApprovedOne)
{
    setHealthy(boot_test::kLegacyStabilityWindowMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kLegacyStabilityWindowMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Without Wi-Fi the image is never confirmed, however long it runs.
// uses-cert: stamp GOLD 7573-23C9-B525-E540
TEST_F(ConfirmCycleTest, WithoutWifiNothingIsConfirmed)
{
    setWifiDown(boot::kStabilityWindowMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot::kStabilityWindowMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A check that is not passed at the window blocks the confirmation: a
/// failed check rejects the image, a check that did not run waits.
// uses-cert: stamp GOLD 7F6C-FCC2-24D7-AA5A
TEST_F(ConfirmCycleTest, EveryCheckMustPassBeforeConfirmation)
{
    for (const auto check : fixtures::kAllChecks) {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(check, boot::CheckResult::NotRun);
        selfTest_.setReport(report);
        setHealthy(boot::kStabilityWindowMs);
        stepAt(boot::kStabilityWindowMs);
    }
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A failed check rejects the image at once, even before the window.
// uses-cert: stamp GOLD FA27-B030-F07A-1B6A
TEST_F(ConfirmCycleTest, FailedCheckRejectsAtOnce)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot::kStabilityWindowMs - 1);
    stepAt(boot::kStabilityWindowMs - 1);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// A stuck task rejects the image.
// uses-cert: stamp GOLD 1939-212E-8115-B983
TEST_F(ConfirmCycleTest, StuckTaskRejectsTheImage)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot::kStabilityWindowMs);
    stepAt(boot::kStabilityWindowMs);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Once rejected, the cycle does not reject the same image again.
// uses-cert: stamp GOLD 4B44-F866-0439-7771
TEST_F(ConfirmCycleTest, RejectIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot::kStabilityWindowMs);
    stepAt(boot::kStabilityWindowMs);
    stepAt(boot::kStabilityWindowMs + 1);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}

/// Once confirmed, the cycle does not confirm the image again.
// uses-cert: stamp GOLD AB3C-8B0D-B3B9-3B90
TEST_F(ConfirmCycleTest, ConfirmIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot::kStabilityWindowMs);
    stepAt(boot::kStabilityWindowMs);
    stepAt(boot::kStabilityWindowMs + 1);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A failed confirmation keeps the counter and is retried on the next step.
// uses-cert: stamp GOLD 4A82-4740-8C0A-92AA
TEST_F(ConfirmCycleTest, FailedConfirmIsRetriedAndKeepsTheCounter)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot::kStabilityWindowMs);
    history_.setAbnormalCount(2);
    control_.failConfirm();
    const auto first = cycle().step(boot::kStabilityWindowMs);
    EXPECT_FALSE(first.has_value());
    EXPECT_EQ(history_.abnormalCount().value(), 2U);
    stepAt(boot::kStabilityWindowMs + 1);
    EXPECT_EQ(log_.countOf("control.confirm"), 2U);
}

/// A failed rejection is reported and retried on the next step.
// uses-cert: stamp GOLD F270-6772-4181-6F99
TEST_F(ConfirmCycleTest, FailedRejectIsReportedAndRetried)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Nvs, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot::kStabilityWindowMs);
    control_.failReject();
    EXPECT_FALSE(cycle().step(boot::kStabilityWindowMs).has_value());
    stepAt(boot::kStabilityWindowMs + 1);
    EXPECT_EQ(log_.countOf("control.reject"), 2U);
}

/// The checks are read again once per recheck period, not at every confirm
/// poll: a check that was NotRun before the window can change during it.
// uses-cert: stamp GOLD 0591-DDA5-A48E-6184
TEST_F(ConfirmCycleTest, TheChecksAreRecheckedOncePerRecheckPeriod)
{
    setHealthy(0);
    const std::uint32_t horizonMs =
        static_cast<std::uint32_t>(boot_test::kRecheckedPeriods)
        * boot::kRecheckPeriodMs;
    for (std::uint32_t nowMs = 0; nowMs < horizonMs;
         nowMs += boot::kConfirmPollMs) {
        stepAt(nowMs);
    }
    EXPECT_EQ(selfTest_.rechecks(), boot_test::kRecheckedPeriods);
}
