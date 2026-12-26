// uses-cert: stamp-file GOLD A8F4-ACB7-E20E-05D5
/// @file
/// Host tests of the consent that follows the release site during the trial
/// (v0.14.2): a release or a withdrawal seen without a restart, and the
/// window shown before the consent.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "site_consent_fixture.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using site_consent_test::SiteConsentTest;
using test_time::at;

}  // namespace
/// The case of board 3 on 26/12: approved at the boot, released during the
/// trial. The scope is raised without a restart.
// uses-cert: stamp GOLD C413-E6B2-DCC1-2A6B
TEST_F(SiteConsentTest, AReleaseDuringTheTrialRaisesTheScope)
{
    board_.site.approval.approve();
    step();
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
    board_.site.approval.release();
    step();
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Release);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Released);
    EXPECT_EQ(board_.consent.writes(), 2U);
}

/// A withdrawn image loses the consent of the site before the confirmation.
// uses-cert: stamp GOLD 1E5B-E733-1EA4-62F8
TEST_F(SiteConsentTest, AWithdrawalTakesTheConsentOfTheSiteBack)
{
    board_.site.approval.release();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.followSite();
    board_.site.approval.withhold();
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Withheld);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
}

/// A release taken back while the image is still approved leaves the Trial
/// scope, and with it the hour.
// uses-cert: stamp GOLD 6285-9CA7-9E07-0961
TEST_F(SiteConsentTest, AReleaseTakenBackLeavesTheTrialScope)
{
    board_.site.approval.release();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.followSite();
    board_.site.approval.approve();
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Approved);
}

/// The Release scope is given once a boot: once taken back, a new release
/// read in the same boot gives Trial only.
// uses-cert: stamp GOLD 16F2-B2C8-19F7-3572
TEST_F(SiteConsentTest, AReleaseTakenBackIsNotGivenAgainInTheBoot)
{
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.approval.release();
    board_.site.hook.followSite();
    board_.site.approval.approve();
    board_.site.hook.followSite();
    board_.site.approval.release();
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Approved);
}

/// A confirmed image asks nothing more, whatever the site says.
// uses-cert: stamp GOLD FDEF-3818-09DE-9187
TEST_F(SiteConsentTest, TheQuestionsEndWithTheConfirmation)
{
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    const std::size_t asked = board_.site.approval.reads();
    board_.site.approval.withhold();
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), asked);
    EXPECT_EQ(confirmations(), 1U);
}


/// A released image shows its five minutes from the first read of the site,
/// before any consent.
// uses-cert: stamp GOLD 221F-2968-2686-2BE8
TEST_F(SiteConsentTest, AReleaseIsShownBeforeTheConsent)
{
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    EXPECT_EQ(board_.progress.window(), boot::kReleaseAnalogWindow);
    EXPECT_EQ(board_.consent.writes(), 0U);
}

/// An approved image, or one with no answer, shows the hour.
// uses-cert: stamp GOLD 8CA2-0A52-9998-220F
TEST_F(SiteConsentTest, AnApprovalShowsTheHour)
{
    board_.site.approval.approve();
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    EXPECT_EQ(board_.progress.window(), boot::kConfirmAnalogWindow);
}

/// A release withdrawn before the consent shows the hour again.
// uses-cert: stamp GOLD 57F4-A346-D356-9984
TEST_F(SiteConsentTest, AWithdrawnReleaseShowsTheHourAgain)
{
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    board_.site.approval.withhold();
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    EXPECT_EQ(board_.progress.window(), boot::kConfirmAnalogWindow);
}

/// The window shown decides nothing: with the consent of the owner, a
/// release of the site neither shows nor gives five minutes.
// uses-cert: stamp GOLD 450D-5D49-8821-4DD9
TEST_F(SiteConsentTest, TheShownWindowDecidesNothing)
{
    static_cast<void>(board_.consent.grant());
    board_.site.approval.release();
    for (std::size_t round = 0; round < boot_test::kRaceRounds; ++round) {
        static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    }
    EXPECT_EQ(board_.progress.window(), boot::kConfirmAnalogWindow);
    EXPECT_EQ(confirmations(), 0U);
}

/// Review of G (G2): after a no of the owner no consent will come, so a
/// release of the site shows the hour, not five minutes.
// uses-cert: stamp GOLD BC11-531B-828B-1247
TEST_F(SiteConsentTest, ANoOfTheOwnerShowsTheHour)
{
    static_cast<void>(board_.consent.withdraw());
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    static_cast<void>(cycle_.step(at(boot_test::kOneMinuteMs)));
    EXPECT_EQ(board_.progress.window(), boot::kConfirmAnalogWindow);
}
