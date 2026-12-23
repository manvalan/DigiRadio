// uses-cert: stamp-file GOLD B5D9-3DBF-015B-42B7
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

/// One boot of the board: its own consent in RAM under the real cycle and
/// route, with the hour matured and every check passed.
// uses-cert: stamp GOLD 5562-3F8E-13F4-424D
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
    // uses-cert: stamp GOLD 9951-5C08-B2D5-F8B5
    boot::HttpStatus post(const char* body)
    {
        boot::ConsentEndpoint endpoint{consent_, board_.progress};
        return endpoint
            .handle(boot::HttpRequest{boot::HttpMethod::Post,
                                      boot::kConfirmConsentPath, body})
            .status;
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
                                    board_.site.hook}},
        boot::kConfirmAnalogWindow};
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
