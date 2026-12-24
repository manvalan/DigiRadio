// uses-cert: stamp-file GOLD 2341-7F92-7363-3E76
/// @file
/// Host tests of the short window for a release Michele already tried:
/// the scope of a site verdict, the kind of a version and the windows.

#include <gtest/gtest.h>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/release_version.hpp"
#include "boot/self_test_report.hpp"
#include "boot/site_consent_hook.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// One second, the step that separates waiting from confirming.
constexpr core::Delay<core::s> kOneSecond{1};

/// Snapshot of a board in which every condition is good after an hour.
// uses-cert: stamp GOLD FA28-273B-7EA9-D93A
boot::HealthSnapshot healthyBoard()
{
    return boot::HealthSnapshot{.uptime = at(boot_test::kOneHourMs),
                                .wifiConnected = true,
                                .httpResponding = true,
                                .taskStuck = false,
                                .historyWrite = boot::HistoryHealth::Ok};
}

/// Evidence with the given consent, scope and analog-on time.
// uses-cert: stamp GOLD DF37-B1D0-248C-8038
boot::ConfirmEvidence evidenceOf(boot::ConfirmConsent consent,
                                 boot::ConsentScope scope,
                                 core::Delay<core::s> analogOn)
{
    return boot::ConfirmEvidence{analogOn, consent, scope,
                                 boot::StableWrite::Recorded};
}

/// What the product policy decides with every check passed.
// uses-cert: stamp GOLD 2992-8357-0AB1-DBBE
boot::ConfirmDecision decide(boot::ConsentScope scope,
                             core::Delay<core::s> analogOn)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    return policy.evaluate(
        healthyBoard(), fixtures::passedReport(),
        evidenceOf(boot::ConfirmConsent::Granted, scope, analogOn));
}

}  // namespace

// uses-cert: stamp GOLD 1A14-9E8E-3111-AFF7
TEST(ReleaseScope, EveryVerdictHasItsScope)
{
    EXPECT_EQ(boot::scopeOf(boot::ApprovalVerdict::Approved),
              boot::ConsentScope::Trial);
    EXPECT_EQ(boot::scopeOf(boot::ApprovalVerdict::Released),
              boot::ConsentScope::Release);
    EXPECT_FALSE(boot::scopeOf(boot::ApprovalVerdict::Withheld).has_value());
}

// uses-cert: stamp GOLD 0785-1974-1443-0A3C
TEST(ReleaseVersion, OnlyAPlainVersionIsARelease)
{
    EXPECT_TRUE(boot::ReleaseVersion::of("v0.13.6").allowsRelease());
    EXPECT_EQ(boot::ReleaseVersion::of("v0.13.6").kind(),
              boot::VersionKind::Clean);
}

// uses-cert: stamp GOLD F42C-B097-9193-8CA2
TEST(ReleaseVersion, EveryOtherTextIsATest)
{
    for (const auto* text : {"v0.13.6-sim", "v0.13.0-1935-g28731ae2",
                             "0.13.6", "", "v0.13", "28731ae2"}) {
        EXPECT_FALSE(boot::ReleaseVersion::of(text).allowsRelease()) << text;
        EXPECT_EQ(boot::ReleaseVersion::of(text).kind(),
                  boot::VersionKind::Test)
            << text;
    }
}

// uses-cert: stamp GOLD 433F-AF7E-2437-67AC
TEST(ReleaseWindow, AReleaseWaitsOneSecondBeforeItsWindow)
{
    EXPECT_EQ(decide(boot::ConsentScope::Release,
                     boot::kReleaseAnalogWindow - kOneSecond),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 47CB-B68D-4D6C-F087
TEST(ReleaseWindow, AReleaseConfirmsWhenItsWindowEnds)
{
    EXPECT_EQ(decide(boot::ConsentScope::Release,
                     boot::kReleaseAnalogWindow),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD E5D6-0BFF-B821-01D5
TEST(ReleaseWindow, ATrialStillWaitsAfterTheShortWindow)
{
    EXPECT_EQ(decide(boot::ConsentScope::Trial, boot::kReleaseAnalogWindow),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(decide(boot::ConsentScope::Trial,
                     boot::kConfirmAnalogWindow - kOneSecond),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD F287-6546-08DA-ADC5
TEST(ReleaseWindow, ATrialConfirmsAfterTheHour)
{
    EXPECT_EQ(decide(boot::ConsentScope::Trial, boot::kConfirmAnalogWindow),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 5AAF-90C8-D59E-3E0F
TEST(ReleaseWindow, AReleaseWithoutConsentNeverConfirms)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    EXPECT_EQ(policy.evaluate(healthyBoard(), fixtures::passedReport(),
                              evidenceOf(boot::ConfirmConsent::Withheld,
                                         boot::ConsentScope::Release,
                                         boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 3D71-C7E3-42B2-6289
TEST(ReleaseWindow, AFailedCheckRejectsARelease)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(policy.evaluate(healthyBoard(), report,
                              evidenceOf(boot::ConfirmConsent::Granted,
                                         boot::ConsentScope::Release,
                                         boot::kReleaseAnalogWindow)),
              boot::ConfirmDecision::Reject);
}

// uses-cert: stamp GOLD FDCE-2F2D-5351-AE53
TEST(ReleaseWindow, ANotRunCheckHoldsARelease)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::NotRun);
    EXPECT_EQ(policy.evaluate(healthyBoard(), report,
                              evidenceOf(boot::ConfirmConsent::Granted,
                                         boot::ConsentScope::Release,
                                         boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 6897-A9C9-3316-9FF0
TEST(ReleaseWindow, EachScopeHasItsWindow)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    EXPECT_EQ(policy.windowOf(boot::ConsentScope::Release),
              boot::kReleaseAnalogWindow);
    EXPECT_EQ(policy.windowOf(boot::ConsentScope::Trial),
              boot::kConfirmAnalogWindow);
}
