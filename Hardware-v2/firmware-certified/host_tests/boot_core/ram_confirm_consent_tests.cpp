// uses-cert: stamp-file GOLD A242-EBE3-5DE9-69B7
/// @file
/// Host tests of the consent in RAM: it lives for one boot. A restart is a
/// new keeper, as the RAM of the board starts again.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/health_report.hpp"
#include "boot/ram_confirm_consent.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using boot::ConfirmConsent;

/// The status of one POST of the owner on the consent route.
// uses-cert: stamp GOLD E205-5BDF-878F-38AE
boot::HttpStatus postConsent(boot::IConfirmConsent& consent,
                             boot::ConfirmProgress& progress,
                             const char* body)
{
    boot::ConsentEndpoint endpoint{consent, progress};
    return endpoint
        .handle(boot::HttpRequest{boot::HttpMethod::Post,
                                  boot::kConfirmConsentPath, body})
        .status;
}

/// One boot of the board: its own consent in RAM under the real cycle and
/// route, with the hour matured and every check passed.
// uses-cert: stamp GOLD 61E5-B09A-2A13-18FC
class Boot {
public:
    /// Powers the analog domain at the start of the boot.
    // uses-cert: stamp GOLD 0FCA-0F00-EF05-9B44
    Boot()
    {
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{
            test_time::at(boot_test::kOneHourMs), true, true, false,
            boot::HistoryHealth::Ok};
        health_.setReport(report);
        selfTest_.setReport(fixtures::passedReport());
        board_.stability.record(boot::StableWrite::Recorded);
        board_.analog.powerOn();
        board_.window.observe(boot::sampleOf(board_.analog),
                              test_time::at(core::Delay<core::ms>{0}));
    }

    /// One cycle step at the matured hour.
    // uses-cert: stamp GOLD 1C72-531E-C7E8-C6A8
    void stepAtTheHour()
    {
        static_cast<void>(
            cycle_.step(test_time::at(boot_test::kOneHourMs)));
    }

    /// The status of one POST on the consent route.
    // uses-cert: stamp GOLD DCB3-074A-051A-8FF1
    boot::HttpStatus post(const char* body)
    {
        return postConsent(consent_, board_.progress, body);
    }

    /// The consent kept by this boot.
    // uses-cert: stamp GOLD 798A-B71F-3228-23E6
    [[nodiscard]] ConfirmConsent consent() const
    {
        return consent_.consent();
    }

    /// Confirmations asked in this boot.
    // uses-cert: stamp GOLD F189-FB4F-070A-691F
    [[nodiscard]] std::size_t confirms() const
    {
        return log_.countOf("control.confirm");
    }

    /// The image reads Valid, as after a confirmation in an earlier boot.
    // uses-cert: stamp GOLD 72EC-4542-CB5B-7690
    void startConfirmed()
    {
        board_.image.setState(boot::BootImageState::Valid);
    }

private:
    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    boot::RamConfirmConsent consent_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{
            health_, selfTest_, control_,
            boot::ConfirmConditions{board_.analog, board_.window, consent_,
                                    board_.progress, board_.stability,
                                    board_.site.hook,
                                    board_.rejection.restart},
            board_.switchNote},
        boot::kConfirmAnalogWindow};
};

/// One boot with the two voices on the same consent in RAM: the owner on the
/// route and the release site through the real hook, at the Ready stage.
// uses-cert: stamp GOLD A4E8-0E96-893C-8703
class OwnerAndSite {
public:
    /// The board has passed what the confirmation asks for.
    // uses-cert: stamp GOLD 30A2-16E8-B344-9D4D
    OwnerAndSite()
    {
        board_.progress.publish(boot::ConfirmReadiness::Ready);
    }

    /// One POST of the owner on the consent route.
    // uses-cert: stamp GOLD 3688-83A5-6678-E071
    boot::HttpStatus post(const char* body)
    {
        return postConsent(consent_, board_.progress, body);
    }

    /// The site approves the running image and is asked.
    // uses-cert: stamp GOLD B869-0197-06A2-3065
    void siteApproves()
    {
        site_.approval.approve();
        site_.hook.followSite();
    }

    /// The consent kept by this boot.
    // uses-cert: stamp GOLD 6523-0AC2-CBCF-9D66
    [[nodiscard]] ConfirmConsent consent() const
    {
        return consent_.consent();
    }

    /// Who gave the consent kept by this boot.
    // uses-cert: stamp GOLD 547A-EA37-7773-0F94
    [[nodiscard]] boot::ConsentSource source() const
    {
        return consent_.source();
    }

    /// What the hook reports of the site.
    // uses-cert: stamp GOLD 1840-97BA-D888-379C
    [[nodiscard]] boot::SiteAnswer siteAnswer() const
    {
        return site_.hook.answer();
    }

private:
    fakes::FakeConfirmation board_;
    boot::RamConfirmConsent consent_;
    fakes::FakeSite site_{consent_, board_.progress};
};

}  // namespace

// uses-cert: stamp GOLD 29F3-48AC-832D-2080
TEST(RamConfirmConsent, TheDefaultIsWithheld)
{
    const boot::RamConfirmConsent consent;
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 3916-A77A-33D8-6E17
TEST(RamConfirmConsent, AGivenConsentIsReadInTheSameBoot)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.grant().has_value());
    EXPECT_EQ(consent.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 83FB-6191-3701-E320
TEST(RamConfirmConsent, WithheldTakesTheConsentBack)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.grant().has_value());
    ASSERT_EQ(consent.consent(), ConfirmConsent::Granted);
    ASSERT_TRUE(consent.withdraw().has_value());
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 78CC-D0C0-956C-D96D
TEST(RamConfirmConsent, ARestartBeforeTheConfirmationWithholds)
{
    Boot first;
    first.stepAtTheHour();
    ASSERT_EQ(first.post("granted"), boot::HttpStatus::Ok);
    ASSERT_EQ(first.consent(), ConfirmConsent::Granted);
    Boot second;
    second.stepAtTheHour();
    second.stepAtTheHour();
    EXPECT_EQ(second.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(second.confirms(), 0U);
}

// uses-cert: stamp GOLD 148D-DED7-5790-1C8F
TEST(RamConfirmConsent, ANewConsentAfterARestartConfirms)
{
    Boot second;
    second.stepAtTheHour();
    ASSERT_EQ(second.post("granted"), boot::HttpStatus::Ok);
    second.stepAtTheHour();
    EXPECT_EQ(second.confirms(), 1U);
}

// uses-cert: stamp GOLD 7E51-1DB9-D4FE-B1E0
TEST(RamConfirmConsent, AConfirmedImageAfterARestartTakesNoConsent)
{
    Boot later;
    later.startConfirmed();
    later.stepAtTheHour();
    EXPECT_EQ(later.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(later.post("granted"), boot::HttpStatus::Conflict);
    EXPECT_EQ(later.post("withheld"), boot::HttpStatus::Conflict);
    EXPECT_EQ(later.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD D091-3862-855C-9F5F
TEST(RamConfirmConsent, ANoOfTheOwnerWinsOverALaterYesOfTheSite)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("withheld"), boot::HttpStatus::Ok);
    boot.siteApproves();
    EXPECT_EQ(boot.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(boot.siteAnswer(), boot::SiteAnswer::Withheld);
}

// uses-cert: stamp GOLD A822-B9BD-370A-6B28
TEST(RamConfirmConsent, ALaterYesOfTheOwnerUndoesTheNo)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("withheld"), boot::HttpStatus::Ok);
    boot.siteApproves();
    ASSERT_EQ(boot.post("granted"), boot::HttpStatus::Ok);
    EXPECT_EQ(boot.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD A428-9068-BA1E-A1E6
TEST(RamConfirmConsent, WithoutAWordOfTheOwnerTheSiteGivesTheConsent)
{
    OwnerAndSite boot;
    boot.siteApproves();
    EXPECT_EQ(boot.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(boot.siteAnswer(), boot::SiteAnswer::Approved);
}

// uses-cert: stamp GOLD 1888-3CF0-A8B4-30D0
TEST(RamConfirmConsent, ARestartForgetsTheNoOfTheOwner)
{
    OwnerAndSite first;
    ASSERT_EQ(first.post("withheld"), boot::HttpStatus::Ok);
    OwnerAndSite second;
    second.siteApproves();
    EXPECT_EQ(second.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 74E1-8219-6C71-8F49
TEST(RamConfirmConsent, TheSourceIsWhoGaveTheConsent)
{
    OwnerAndSite boot;
    EXPECT_EQ(boot.source(), boot::ConsentSource::None);
    boot.siteApproves();
    EXPECT_EQ(boot.source(), boot::ConsentSource::Site);
    ASSERT_EQ(boot.post("granted"), boot::HttpStatus::Ok);
    EXPECT_EQ(boot.source(), boot::ConsentSource::Owner);
    ASSERT_EQ(boot.post("withheld"), boot::HttpStatus::Ok);
    EXPECT_EQ(boot.source(), boot::ConsentSource::None);
}

// uses-cert: stamp GOLD 9BF8-A1F2-C63F-CE2E
TEST(RamConfirmConsent, AYesOfTheSiteKeepsTheSourceOfTheOwner)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("granted"), boot::HttpStatus::Ok);
    boot.siteApproves();
    EXPECT_EQ(boot.source(), boot::ConsentSource::Owner);
}

/// The word of the site follows the site: up to Release, down to Trial, and
/// back to none when the image is withdrawn.
// uses-cert: stamp GOLD B2ED-8460-56C0-FEC3
TEST(RamConfirmConsent, TheWordOfTheSiteFollowsTheSite)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.followSite(boot::ConsentScope::Trial));
    EXPECT_EQ(consent.scope(), boot::ConsentScope::Trial);
    ASSERT_TRUE(consent.followSite(boot::ConsentScope::Release));
    EXPECT_EQ(consent.scope(), boot::ConsentScope::Release);
    ASSERT_TRUE(consent.followSite(boot::ConsentScope::Trial));
    EXPECT_EQ(consent.scope(), boot::ConsentScope::Trial);
    ASSERT_TRUE(consent.followSite(std::nullopt));
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(consent.source(), boot::ConsentSource::None);
}

/// The site never takes back the yes of the owner.
// uses-cert: stamp GOLD 0919-9223-B2D7-D1D5
TEST(RamConfirmConsent, TheSiteNeverTakesTheYesOfTheOwnerBack)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.grant());
    ASSERT_TRUE(consent.followSite(std::nullopt));
    EXPECT_EQ(consent.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(consent.source(), boot::ConsentSource::Owner);
}

/// The site never writes over the no of the owner, not even a release.
// uses-cert: stamp GOLD F8B3-7D08-A99B-9930
TEST(RamConfirmConsent, TheSiteNeverWritesOverTheNoOfTheOwner)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.withdraw());
    EXPECT_EQ(consent.followSite(boot::ConsentScope::Release).error(),
              boot::ConsentError::RefusedByOwner);
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(consent.scope(), boot::ConsentScope::Trial);
}

/// The no of the owner is told until the owner says yes.
// uses-cert: stamp GOLD C2A1-F636-530F-C0E1
TEST(RamConfirmConsent, TheNoOfTheOwnerIsToldUntilAYes)
{
    boot::RamConfirmConsent consent;
    EXPECT_FALSE(consent.refusedByOwner());
    ASSERT_TRUE(consent.withdraw());
    EXPECT_TRUE(consent.refusedByOwner());
    ASSERT_TRUE(consent.grant());
    EXPECT_FALSE(consent.refusedByOwner());
}
