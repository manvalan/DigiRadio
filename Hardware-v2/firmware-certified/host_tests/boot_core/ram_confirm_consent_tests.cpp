// uses-cert: stamp-file GOLD 5087-0AAB-7405-850C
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
// uses-cert: stamp GOLD 13A7-2C0B-EF3B-89DC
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
// uses-cert: stamp GOLD C708-4325-9E57-0866
class Boot {
public:
    /// Powers the analog domain at the start of the boot.
    // uses-cert: stamp GOLD 61FC-7189-527A-8BD9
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
    // uses-cert: stamp GOLD A2E1-0455-1979-F30B
    void stepAtTheHour()
    {
        static_cast<void>(
            cycle_.step(test_time::at(boot_test::kOneHourMs)));
    }

    /// The status of one POST on the consent route.
    // uses-cert: stamp GOLD 248F-5638-51D6-FA69
    boot::HttpStatus post(const char* body)
    {
        return postConsent(consent_, board_.progress, body);
    }

    /// The consent kept by this boot.
    // uses-cert: stamp GOLD D562-42C0-1853-5DD5
    [[nodiscard]] ConfirmConsent consent() const
    {
        return consent_.consent();
    }

    /// Confirmations asked in this boot.
    // uses-cert: stamp GOLD A69C-B5BF-2974-B9D6
    [[nodiscard]] std::size_t confirms() const
    {
        return log_.countOf("control.confirm");
    }

    /// The image reads Valid, as after a confirmation in an earlier boot.
    // uses-cert: stamp GOLD 86D2-D98B-113C-21B9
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
                                    board_.rejection.restart}},
        boot::kConfirmAnalogWindow};
};

/// One boot with the two voices on the same consent in RAM: the owner on the
/// route and the release site through the real hook, at the Ready stage.
// uses-cert: stamp GOLD 910C-C0B5-D058-B697
class OwnerAndSite {
public:
    /// The board has passed what the confirmation asks for.
    // uses-cert: stamp GOLD 8EB7-08AF-D32F-4975
    OwnerAndSite()
    {
        board_.progress.publish(boot::ConfirmReadiness::Ready);
    }

    /// One POST of the owner on the consent route.
    // uses-cert: stamp GOLD EDBF-D4B8-F843-0F4E
    boot::HttpStatus post(const char* body)
    {
        return postConsent(consent_, board_.progress, body);
    }

    /// The site approves the running image and is asked.
    // uses-cert: stamp GOLD DF68-E9A1-AF3F-9CE9
    void siteApproves()
    {
        site_.approval.approve();
        site_.hook.askUntilApproved();
    }

    /// The consent kept by this boot.
    // uses-cert: stamp GOLD C710-C8C3-61A6-1BF5
    [[nodiscard]] ConfirmConsent consent() const
    {
        return consent_.consent();
    }

    /// Who gave the consent kept by this boot.
    // uses-cert: stamp GOLD F70B-86CA-C44C-2EA6
    [[nodiscard]] boot::ConsentSource source() const
    {
        return consent_.source();
    }

    /// What the hook reports of the site.
    // uses-cert: stamp GOLD C82A-FCC4-863F-4616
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

// uses-cert: stamp GOLD 9601-2A90-B020-3FCC
TEST(RamConfirmConsent, TheDefaultIsWithheld)
{
    const boot::RamConfirmConsent consent;
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 2F76-6D2C-5D5E-D216
TEST(RamConfirmConsent, AGivenConsentIsReadInTheSameBoot)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.grant().has_value());
    EXPECT_EQ(consent.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD E12D-A304-BECB-8AF6
TEST(RamConfirmConsent, WithheldTakesTheConsentBack)
{
    boot::RamConfirmConsent consent;
    ASSERT_TRUE(consent.grant().has_value());
    ASSERT_EQ(consent.consent(), ConfirmConsent::Granted);
    ASSERT_TRUE(consent.withdraw().has_value());
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 9073-5A9E-FED1-8C74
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

// uses-cert: stamp GOLD AB1D-2F92-C42E-88AC
TEST(RamConfirmConsent, ANewConsentAfterARestartConfirms)
{
    Boot second;
    second.stepAtTheHour();
    ASSERT_EQ(second.post("granted"), boot::HttpStatus::Ok);
    second.stepAtTheHour();
    EXPECT_EQ(second.confirms(), 1U);
}

// uses-cert: stamp GOLD 4AD1-8F83-5DEF-C479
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

// uses-cert: stamp GOLD 7A58-ECB0-2D96-A88F
TEST(RamConfirmConsent, ANoOfTheOwnerWinsOverALaterYesOfTheSite)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("withheld"), boot::HttpStatus::Ok);
    boot.siteApproves();
    EXPECT_EQ(boot.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(boot.siteAnswer(), boot::SiteAnswer::Withheld);
}

// uses-cert: stamp GOLD 463E-B1B2-09E0-358D
TEST(RamConfirmConsent, ALaterYesOfTheOwnerUndoesTheNo)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("withheld"), boot::HttpStatus::Ok);
    boot.siteApproves();
    ASSERT_EQ(boot.post("granted"), boot::HttpStatus::Ok);
    EXPECT_EQ(boot.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 2FA4-993E-49A5-F958
TEST(RamConfirmConsent, WithoutAWordOfTheOwnerTheSiteGivesTheConsent)
{
    OwnerAndSite boot;
    boot.siteApproves();
    EXPECT_EQ(boot.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(boot.siteAnswer(), boot::SiteAnswer::Approved);
}

// uses-cert: stamp GOLD 05C5-18F4-2D48-D16A
TEST(RamConfirmConsent, ARestartForgetsTheNoOfTheOwner)
{
    OwnerAndSite first;
    ASSERT_EQ(first.post("withheld"), boot::HttpStatus::Ok);
    OwnerAndSite second;
    second.siteApproves();
    EXPECT_EQ(second.consent(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 0D69-C28E-30FA-6286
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

// uses-cert: stamp GOLD 0D58-2B15-55A3-367B
TEST(RamConfirmConsent, AYesOfTheSiteKeepsTheSourceOfTheOwner)
{
    OwnerAndSite boot;
    ASSERT_EQ(boot.post("granted"), boot::HttpStatus::Ok);
    boot.siteApproves();
    EXPECT_EQ(boot.source(), boot::ConsentSource::Owner);
}
