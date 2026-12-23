// uses-cert: stamp-file GOLD 27FF-596F-AF8F-F2EB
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

/// Evidence with the consent given and the given analog-on time.
// uses-cert: stamp GOLD B0F1-B50E-A4FE-B68A
boot::ConfirmEvidence evidenceAfter(core::Delay<core::s> analogOn)
{
    return boot::ConfirmEvidence{analogOn, boot::ConfirmConsent::Granted,
                                 boot::StableWrite::Recorded};
}

/// Policy built with the confirm window of the product.
// uses-cert: stamp GOLD 74D9-F321-B161-D79F
boot::BootConfirmPolicy productPolicy()
{
    return boot::BootConfirmPolicy{boot::kConfirmAnalogWindow};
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

// uses-cert: stamp GOLD C63A-1614-60C2-D39F
TEST(BootConfirmPolicy, WaitsOneSecondBeforeTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow -
                                core::Delay<core::s>{1})),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 225B-779B-6052-C849
TEST(BootConfirmPolicy, ConfirmsTheInstantTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 9D3C-8929-9923-4CE8
TEST(BootConfirmPolicy, WaitsWithoutConsentHoweverMature)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  boot::ConfirmEvidence{
                      boot::kConfirmAnalogWindow * boot_test::kManyHours,
                      boot::ConfirmConsent::Withheld,
                      boot::StableWrite::Recorded}),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD BF24-9EAD-E339-F0F0
TEST(BootConfirmPolicy, ShorterWindowIsRaisedToTheApprovedMinimum)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow -
                                         core::Delay<core::s>{1}};
    EXPECT_EQ(policy.evaluate(healthyAt(boot_test::kOneHourMs),
                              fixtures::passedReport(),
                              evidenceAfter(boot::kConfirmAnalogWindow -
                                            core::Delay<core::s>{1})),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD C395-1CBB-44D9-9630
TEST(BootConfirmPolicy, MissingWifiWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.wifiConnected = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 875D-1F37-6844-EF45
TEST(BootConfirmPolicy, UnansweredHttpWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.httpResponding = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B4F9-DBA5-7B4A-5787
TEST(BootConfirmPolicy, StuckTaskRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.taskStuck = true;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD CBF1-3D16-D50B-976D
TEST(BootConfirmPolicy, FailedHistoryWriteRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.historyWrite = boot::HistoryHealth::WriteFailed;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD 0176-F9F8-5CFA-CA2A
TEST(BootConfirmPolicy, EveryFailedCheckRejectsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot_test::kOneHourMs),
                      reportWith(check, boot::CheckResult::Failed),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
                  boot::ConfirmDecision::Reject);
    }
}

// uses-cert: stamp GOLD 5357-17DF-BBAE-1221
TEST(BootConfirmPolicy, EveryNotRunCheckWaitsEvenWhenMature)
{
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(productPolicy().evaluate(
                      healthyAt(boot_test::kOneHourMs),
                      reportWith(check, boot::CheckResult::NotRun),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
                  boot::ConfirmDecision::Wait);
    }
}

// uses-cert: stamp GOLD D963-AF7A-FCBF-47DB
TEST(BootConfirmPolicy, NoCheckRecordedWaitsEvenWhenMature)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot_test::kOneHourMs),
                                       boot::SelfTestReport{},
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD A265-1974-CD4B-1519
TEST(BootConfirmPolicy, AFailedCheckRejectsEvenWhenAnotherIsNotRun)
{
    boot::SelfTestReport report = reportWith(boot::CheckId::Nvs,
                                             boot::CheckResult::NotRun);
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot_test::kOneHourMs),
                                       report,
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

/// Until the stable boot is written the image only waits, and nothing is
/// ready for the consent.
// uses-cert: stamp GOLD 7162-5C95-D6EC-8AC1
TEST(BootConfirmPolicy, WaitsUntilTheStableBootIsWritten)
{
    for (const auto write :
         {boot::StableWrite::Pending, boot::StableWrite::Failed}) {
        boot::ConfirmEvidence evidence =
            evidenceAfter(boot::kConfirmAnalogWindow);
        evidence.stableWrite = write;
        const boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
        EXPECT_FALSE(productPolicy().isReady(
            health, fixtures::passedReport(), evidence));
        EXPECT_EQ(productPolicy().evaluate(
                      health, fixtures::passedReport(), evidence),
                  boot::ConfirmDecision::Wait);
    }
}


/// A held report is never ready, even with every check passed.
// uses-cert: stamp GOLD DFE5-48F8-AF62-413C
TEST(BootConfirmPolicy, AHeldReportWaitsEvenWhenEveryCheckPassed)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.holdConfirm();
    const boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    const auto evidence = evidenceAfter(boot::kConfirmAnalogWindow);
    EXPECT_FALSE(productPolicy().isReady(health, report, evidence));
    EXPECT_EQ(productPolicy().evaluate(health, report, evidence),
              boot::ConfirmDecision::Wait);
}

/// The hold does not hide a fault of the image.
// uses-cert: stamp GOLD 19CA-2DB4-3EAB-0C6D
TEST(BootConfirmPolicy, AHeldReportStillRejectsAFailedCheck)
{
    boot::SelfTestReport report =
        reportWith(boot::CheckId::TaskHeartbeat, boot::CheckResult::Failed);
    report.holdConfirm();
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), report,
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}
