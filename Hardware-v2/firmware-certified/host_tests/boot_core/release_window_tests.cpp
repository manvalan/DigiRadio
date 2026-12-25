// uses-cert: stamp-file GOLD DDF3-1652-5CC7-EAAF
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
// uses-cert: stamp GOLD D117-7E63-374C-C205
boot::HealthSnapshot healthyBoard()
{
    return boot::HealthSnapshot{.uptime = at(boot_test::kOneHourMs),
                                .wifiConnected = true,
                                .httpResponding = true,
                                .taskStuck = false,
                                .historyWrite = boot::HistoryHealth::Ok};
}

/// Evidence with the given consent, scope and analog-on time.
// uses-cert: stamp GOLD 3A8D-E67D-B8C5-BAD9
boot::ConfirmEvidence evidenceOf(boot::ConfirmConsent consent,
                                 boot::ConsentScope scope,
                                 core::Delay<core::s> analogOn)
{
    return boot::ConfirmEvidence{analogOn, consent, scope,
                                 boot::StableWrite::Recorded};
}

/// What the product policy decides with every check passed.
// uses-cert: stamp GOLD B917-E207-BD78-C607
boot::ConfirmDecision decide(boot::ConsentScope scope,
                             core::Delay<core::s> analogOn)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    return policy.evaluate(
        healthyBoard(), fixtures::passedReport(),
        evidenceOf(boot::ConfirmConsent::Granted, scope, analogOn));
}

}  // namespace

// uses-cert: stamp GOLD 253E-89AC-D89C-04CB
TEST(ReleaseScope, EveryVerdictHasItsScope)
{
    EXPECT_EQ(boot::scopeOf(boot::ApprovalVerdict::Approved),
              boot::ConsentScope::Trial);
    EXPECT_EQ(boot::scopeOf(boot::ApprovalVerdict::Released),
              boot::ConsentScope::Release);
    EXPECT_FALSE(boot::scopeOf(boot::ApprovalVerdict::Withheld).has_value());
}

// uses-cert: stamp GOLD C516-C3AA-3670-346C
TEST(ReleaseVersion, OnlyAPlainVersionIsARelease)
{
    EXPECT_TRUE(boot::ReleaseVersion::of("v0.13.6").allowsRelease());
    EXPECT_EQ(boot::ReleaseVersion::of("v0.13.6").kind(),
              boot::VersionKind::Clean);
}

// uses-cert: stamp GOLD 18F7-7EC1-A0E0-B2B3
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

// uses-cert: stamp GOLD 1FC3-5C24-0E8B-363A
TEST(ReleaseWindow, AReleaseWaitsOneSecondBeforeItsWindow)
{
    EXPECT_EQ(decide(boot::ConsentScope::Release,
                     boot::kReleaseAnalogWindow - kOneSecond),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B089-6D11-CE06-9C7C
TEST(ReleaseWindow, AReleaseConfirmsWhenItsWindowEnds)
{
    EXPECT_EQ(decide(boot::ConsentScope::Release,
                     boot::kReleaseAnalogWindow),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD F71C-F618-8D60-A2B8
TEST(ReleaseWindow, ATrialStillWaitsAfterTheShortWindow)
{
    EXPECT_EQ(decide(boot::ConsentScope::Trial, boot::kReleaseAnalogWindow),
              boot::ConfirmDecision::Wait);
    EXPECT_EQ(decide(boot::ConsentScope::Trial,
                     boot::kConfirmAnalogWindow - kOneSecond),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD FF6A-DAD4-27EF-38BE
TEST(ReleaseWindow, ATrialConfirmsAfterTheHour)
{
    EXPECT_EQ(decide(boot::ConsentScope::Trial, boot::kConfirmAnalogWindow),
              boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD 9224-0946-2D63-0683
TEST(ReleaseWindow, AReleaseWithoutConsentNeverConfirms)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    EXPECT_EQ(policy.evaluate(healthyBoard(), fixtures::passedReport(),
                              evidenceOf(boot::ConfirmConsent::Withheld,
                                         boot::ConsentScope::Release,
                                         boot::kConfirmAnalogWindow)),
              boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD D072-F67F-DDE2-082E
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

// uses-cert: stamp GOLD 4778-33CF-1B83-332B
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

// uses-cert: stamp GOLD 6A16-2722-9E4F-C8C8
TEST(ReleaseWindow, EachScopeHasItsWindow)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    EXPECT_EQ(policy.windowOf(boot::ConsentScope::Release),
              boot::kReleaseAnalogWindow);
    EXPECT_EQ(policy.windowOf(boot::ConsentScope::Trial),
              boot::kConfirmAnalogWindow);
}

// The site is asked once the short window is matured, before the boot is
// recorded as stable: so the page sees the short window, not the hour.
// uses-cert: stamp GOLD 608A-4E62-6A68-854C
TEST(ReleaseWindow, TheSiteIsAskedBeforeTheStableRecord)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::ConfirmEvidence early{boot::kReleaseAnalogWindow,
                                      boot::ConfirmConsent::Withheld,
                                      boot::ConsentScope::Trial,
                                      boot::StableWrite::Pending};
    EXPECT_TRUE(
        policy.isReadyToAsk(healthyBoard(), fixtures::passedReport(), early));
}

// Without the stable record a release consent still waits.
// uses-cert: stamp GOLD 2B6F-0A53-B1A1-FBF0
TEST(ReleaseWindow, AReleaseWaitsForTheStableRecord)
{
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::ConfirmEvidence early{boot::kReleaseAnalogWindow,
                                      boot::ConfirmConsent::Granted,
                                      boot::ConsentScope::Release,
                                      boot::StableWrite::Pending};
    EXPECT_EQ(
        policy.evaluate(healthyBoard(), fixtures::passedReport(), early),
        boot::ConfirmDecision::Wait);
}
