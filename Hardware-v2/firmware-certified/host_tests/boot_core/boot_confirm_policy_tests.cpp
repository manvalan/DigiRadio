// uses-cert: stamp-file GOLD 5167-4E67-6DC4-E218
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

namespace {

/// Snapshot of a board in which every condition is good at the given uptime.
// uses-cert: stamp GOLD 2367-A2B9-FFA4-5836
boot::HealthSnapshot healthyAt(std::uint32_t uptimeMs)
{
    return boot::HealthSnapshot{.uptimeMs = uptimeMs,
                                .wifiConnected = true,
                                .httpResponding = true,
                                .taskStuck = false,
                                .historyWrite = boot::HistoryHealth::Ok};
}

/// Policy built with the stability window of the product.
// uses-cert: stamp GOLD 9583-32A8-02A8-5C74
boot::BootConfirmPolicy productPolicy()
{
    return boot::BootConfirmPolicy{boot::kStabilityWindowMs};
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

// uses-cert: stamp GOLD D0ED-C129-32B5-1D7C
TEST(BootConfirmPolicy, WaitsOneMillisecondBeforeTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot::kStabilityWindowMs - 1),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD A3AD-A345-743F-06A8
TEST(BootConfirmPolicy, ConfirmsTheInstantTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindowMs),
                                       fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 1591-8142-BCF9-DA55
TEST(BootConfirmPolicy, ConfirmsOneMillisecondAfterTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot::kStabilityWindowMs + 1),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD F151-A444-3514-A169
TEST(BootConfirmPolicy, NothingIsConfirmedBeforeTheApprovedMinimum)
{
    const boot::BootConfirmPolicy policy{boot::kMinimumStabilityWindowMs};
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindowMs - 1),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 5D2E-C322-23E2-0590
TEST(BootConfirmPolicy, ShorterWindowIsRaisedToTheApprovedMinimum)
{
    const boot::BootConfirmPolicy policy{boot::kMinimumStabilityWindowMs - 1};
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindowMs - 1),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindowMs),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD B0D7-84BD-04EA-5430
TEST(BootConfirmPolicy, MissingWifiWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindowMs);
    health.wifiConnected = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 9DBE-C31D-9C0D-49AE
TEST(BootConfirmPolicy, UnansweredHttpWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindowMs);
    health.httpResponding = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 7AF6-8E22-AFDC-BB75
TEST(BootConfirmPolicy, StuckTaskRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindowMs);
    health.taskStuck = true;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD F81F-01E5-D709-53C0
TEST(BootConfirmPolicy, FailedHistoryWriteRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot::kStabilityWindowMs);
    health.historyWrite = boot::HistoryHealth::WriteFailed;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport()),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD E645-F7C2-E2D5-6CEB
TEST(BootConfirmPolicy, EveryFailedCheckRejectsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot::kStabilityWindowMs),
                      reportWith(check, boot::CheckResult::Failed)),
                  boot::ConfirmDecision::Reject);
    }
}

// uses-cert: stamp GOLD 33F8-C980-D89C-3285
TEST(BootConfirmPolicy, EveryNotRunCheckWaitsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot::kStabilityWindowMs),
                      reportWith(check, boot::CheckResult::NotRun)),
                  boot::ConfirmDecision::Wait);
    }
}

// uses-cert: stamp GOLD BEF0-0FEC-1BB6-CAC4
TEST(BootConfirmPolicy, NoCheckRecordedWaitsEvenWhenMature)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindowMs),
                                       boot::SelfTestReport{}),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B62D-912E-F3C6-2357
TEST(BootConfirmPolicy, AFailedCheckRejectsEvenWhenAnotherIsNotRun)
{
    boot::SelfTestReport report = reportWith(boot::CheckId::Nvs,
                                             boot::CheckResult::NotRun);
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot::kStabilityWindowMs),
                                       report),
              boot::ConfirmDecision::Reject);
}

/// A two-minute window from the earlier firmware is raised to the approved
/// minimum, so a healthy boot at two minutes still waits.
// uses-cert: stamp GOLD C966-5380-7192-D034
TEST(BootConfirmPolicy, LegacyTwoMinuteWindowIsRaisedToTheMinimum)
{
    const boot::BootConfirmPolicy policy{boot_test::kLegacyStabilityWindowMs};
    EXPECT_EQ(policy.evaluate(
                  healthyAt(boot_test::kLegacyStabilityWindowMs),
                  fixtures::passedReport()),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(policy.evaluate(healthyAt(boot::kMinimumStabilityWindowMs),
                              fixtures::passedReport()),
              boot::ConfirmDecision::Confirm);
}
