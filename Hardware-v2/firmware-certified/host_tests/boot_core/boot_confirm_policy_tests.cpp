// uses-cert: stamp-file GOLD B4FB-8C4D-3967-5E19
/// @file
/// Host tests of the decision to confirm, wait or reject the running image.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/self_test_report.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Snapshot of a board in which every condition is good at the given uptime.
// uses-cert: stamp GOLD 9687-5B40-1D44-4392
boot::HealthSnapshot healthyAt(core::Delay<core::ms> uptime)
{
    return boot::HealthSnapshot{.uptime = at(uptime),
                                .wifiConnected = true,
                                .httpResponding = true,
                                .taskStuck = false,
                                .historyWrite = boot::HistoryHealth::Ok};
}

/// Policy built with the stability window of the product.
// uses-cert: stamp GOLD 0D41-669C-0C26-DA5E
boot::BootConfirmPolicy productPolicy()
{
    return boot::BootConfirmPolicy{boot::kStabilityWindow};
}

/// Report with every check passed, except the given one set to result.
// uses-cert: stamp GOLD A29C-0B1F-3ED8-15D1
boot::SelfTestReport reportWith(boot::CheckId check,
                                boot::CheckResult result)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(check, result);
    return report;
}

}  // namespace

// uses-cert: stamp GOLD 1DCC-D2A7-6945-DFE4
TEST(BootConfirmPolicy, WaitsOneMillisecondBeforeTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot::kStabilityWindow - core::Delay<core::ms>{1}),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 5BF0-9F3E-4ABC-2BD8
TEST(BootConfirmPolicy, ConfirmsTheInstantTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindow),
                                       fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 4DF7-B895-8354-6ADD
TEST(BootConfirmPolicy, ConfirmsOneMillisecondAfterTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot::kStabilityWindow + core::Delay<core::ms>{1}),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 422E-AA2B-8B9B-EB8A
TEST(BootConfirmPolicy, NothingIsConfirmedBeforeTheApprovedMinimum)
{
    const boot::BootConfirmPolicy policy{boot::kMinimumStabilityWindow};
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindow -
                                        core::Delay<core::ms>{1}),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD CD20-EF48-E4B7-AE99
TEST(BootConfirmPolicy, ShorterWindowIsRaisedToTheApprovedMinimum)
{
    const boot::BootConfirmPolicy policy{boot::kMinimumStabilityWindow -
                                         core::Delay<core::ms>{1}};
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindow -
                                        core::Delay<core::ms>{1}),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindow),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD FE77-3D60-59D2-862F
TEST(BootConfirmPolicy, MissingWifiWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindow);
    health.wifiConnected = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B973-3BE1-ECFE-1952
TEST(BootConfirmPolicy, UnansweredHttpWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindow);
    health.httpResponding = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD A302-05AE-F50D-5520
TEST(BootConfirmPolicy, StuckTaskRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindow);
    health.taskStuck = true;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD AD84-7811-52D4-D819
TEST(BootConfirmPolicy, FailedHistoryWriteRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindow);
    health.historyWrite = boot::HistoryHealth::WriteFailed;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD E704-6287-BD72-F2EC
TEST(BootConfirmPolicy, EveryFailedCheckRejectsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot::kStabilityWindow),
                      reportWith(check, boot::CheckResult::Failed)),
                  boot::ConfirmDecision::Reject);
    }
}

// uses-cert: stamp GOLD 90B8-01A8-F77E-F9FC
TEST(BootConfirmPolicy, EveryNotRunCheckWaitsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot::kStabilityWindow),
                      reportWith(check, boot::CheckResult::NotRun)),
                  boot::ConfirmDecision::Wait);
    }
}

// uses-cert: stamp GOLD 3333-ACF1-2243-3482
TEST(BootConfirmPolicy, NoCheckRecordedWaitsEvenWhenMature)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindow),
                                       boot::SelfTestReport{}),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 0272-7039-BD59-877C
TEST(BootConfirmPolicy, AFailedCheckRejectsEvenWhenAnotherIsNotRun)
{
    boot::SelfTestReport report = reportWith(boot::CheckId::Nvs,
                                             boot::CheckResult::NotRun);
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindow),
                                       report),
              boot::ConfirmDecision::Reject);
}

/// A two-minute window from the earlier firmware is raised to the approved
/// minimum, so a healthy boot at two minutes still waits.
// uses-cert: stamp GOLD 1D0F-CA4F-9939-ACBE
TEST(BootConfirmPolicy, LegacyTwoMinuteWindowIsRaisedToTheMinimum)
{
    const boot::BootConfirmPolicy policy{boot_test::kLegacyStabilityWindow};
    EXPECT_EQ(policy.evaluate(
                  healthyAt(boot_test::kLegacyStabilityWindow),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindow),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

/// Until main composes every check, CompositionComplete stays NotRun: a
/// healthy image keeps waiting for hours and is never confirmed.
// uses-cert: stamp GOLD 9F32-96B9-026B-F4DE
TEST(BootConfirmPolicy, UncomposedChecksWaitForHours)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kHoursOfUptime),
                  reportWith(boot::CheckId::CompositionComplete,
                             boot::CheckResult::NotRun)),
              boot::ConfirmDecision::Wait);
}
