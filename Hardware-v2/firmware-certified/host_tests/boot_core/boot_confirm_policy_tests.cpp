// uses-cert: stamp-file GOLD 5571-61F9-91A3-095F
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
// uses-cert: stamp GOLD 3E41-9687-1645-4BBF
boot::HealthSnapshot healthyAt(core::Delay<core::ms> uptime)
{
    return boot::HealthSnapshot{.uptime = at(uptime),
                                .wifiConnected = true,
                                .httpResponding = true,
                                .taskStuck = false,
                                .historyWrite = boot::HistoryHealth::Ok};
}

/// Evidence with the consent given and the given analog-on time.
// uses-cert: stamp GOLD EC2A-3C69-8551-EFB9
boot::ConfirmEvidence evidenceAfter(core::Delay<core::s> analogOn)
{
    return boot::ConfirmEvidence{analogOn, boot::ConfirmConsent::Granted,
                                 boot::ConsentScope::Trial,
                                 boot::StableWrite::Recorded};
}

/// Policy built with the confirm window of the product.
// uses-cert: stamp GOLD 23BC-A1AC-3D9A-54A9
boot::BootConfirmPolicy productPolicy()
{
    return boot::BootConfirmPolicy{boot::kConfirmAnalogWindow};
}

/// Report with every check passed, except the given one set to result.
// uses-cert: stamp GOLD D8C6-FB0B-9E86-8497
boot::SelfTestReport reportWith(boot::CheckId check,
                                boot::CheckResult result)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(check, result);
    return report;
}

}  // namespace

// uses-cert: stamp GOLD 96FA-86DA-52F2-4708
TEST(BootConfirmPolicy, WaitsOneSecondBeforeTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow -
                                core::Delay<core::s>{1})),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 70B0-2135-7BCE-742B
TEST(BootConfirmPolicy, ConfirmsTheInstantTheWindowEnds)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 0D00-7E99-E222-A41A
TEST(BootConfirmPolicy, WaitsWithoutConsentHoweverMature)
{
    EXPECT_EQ(productPolicy().evaluate(
                  healthyAt(boot_test::kOneHourMs), fixtures::passedReport(),
                  boot::ConfirmEvidence{
                      boot::kConfirmAnalogWindow * boot_test::kManyHours,
                      boot::ConfirmConsent::Withheld,
                      boot::ConsentScope::Trial,
                      boot::StableWrite::Recorded}),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD A3ED-FC77-D4A2-3E6E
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

// uses-cert: stamp GOLD 0F07-9727-C1BD-5A8E
TEST(BootConfirmPolicy, MissingWifiWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.wifiConnected = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 98DB-B267-D1F1-96DA
TEST(BootConfirmPolicy, UnansweredHttpWaitsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.httpResponding = false;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 8723-05F4-3B51-3B07
TEST(BootConfirmPolicy, StuckTaskRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.taskStuck = true;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD 60C6-E8EA-59C0-09FA
TEST(BootConfirmPolicy, FailedHistoryWriteRejectsEvenWhenMature)
{
    boot::HealthSnapshot health = healthyAt(boot_test::kOneHourMs);
    health.historyWrite = boot::HistoryHealth::WriteFailed;
    EXPECT_EQ(productPolicy().evaluate(health, fixtures::passedReport(),
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD DE9D-EC2F-CB19-4741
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

// uses-cert: stamp GOLD EA40-7DFE-D484-15A4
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

// uses-cert: stamp GOLD AA1C-5335-CEE8-F8D6
TEST(BootConfirmPolicy, NoCheckRecordedWaitsEvenWhenMature)
{
    EXPECT_EQ(productPolicy().evaluate(healthyAt(boot_test::kOneHourMs),
                                       boot::SelfTestReport{},
                  evidenceAfter(boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B165-156B-BFC0-8344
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
// uses-cert: stamp GOLD BA44-EA6F-03F0-B4FE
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

