// uses-cert: stamp-file GOLD F03A-5CA2-032E-20B7
/// @file
/// Host tests of the confirm cycle: it confirms only after one hour with the
/// analog domain on, every check passed and the consent given; it rejects at
/// once on a fault.

#include <cstddef>
#include <array>
#include <cstdint>
#include <optional>
#include <utility>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 5DDB-8E3C-0D33-982D
boot::HealthReport healthAt(core::Delay<core::ms> uptime)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(uptime), true, true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.slot.index = boot::SlotNumber{0};
    report.slot.content = boot::SlotContent::Production;
    return report;
}

}  // namespace

/// Fixture with every source of the cycle, and a healthy board.
// uses-cert: stamp GOLD A6E6-2AAF-8497-F992
class ConfirmCycleTest : public ::testing::Test {
protected:
    /// The analog domain is on since the boot and the consent is given.
    // uses-cert: stamp GOLD 3A79-77B1-B38D-2140
    ConfirmCycleTest()
    {
        conditions_.stability.record(boot::StableWrite::Recorded);
        conditions_.arrange(at(core::Delay<core::ms>{0}));
    }

    /// Sets the health the sources report, at the given uptime.
    // uses-cert: stamp GOLD 314E-7B16-AA1B-1C16
    void setHealthy(core::Delay<core::ms> uptime)
    {
        health_.setReport(healthAt(uptime));
    }

    /// Sets a board whose Wi-Fi link is down, at the given uptime.
    // uses-cert: stamp GOLD 09D9-49FA-A808-6668
    void setWifiDown(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.wifiConnected = false;
        health_.setReport(report);
    }

    /// Sets a board with a supervised task that has stopped, at the uptime.
    // uses-cert: stamp GOLD 6819-93DB-454C-AA95
    void setTaskStuck(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.taskStuck = true;
        health_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD 3954-C043-6E61-92AA
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle().step(at(now)));
    }

    /// Cycle over the fixture's sources, with the approved window.
    // uses-cert: stamp GOLD C9F1-5D15-4C74-DA9A
    boot::ConfirmCycle& cycle()
    {
        return *cycle_;
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation conditions_;
    std::optional<boot::ConfirmCycle> cycle_{
        std::in_place,
        boot::ConfirmSources{health_, selfTest_, control_,
                             conditions_.conditions()},
        boot::kConfirmAnalogWindow};
};

/// Before the stability window nothing is confirmed or rejected.
// uses-cert: stamp GOLD E888-5BAC-6378-37E1
TEST_F(ConfirmCycleTest, BeforeTheWindowNothingHappens)
{
    setHealthy(boot_test::kJustUnderOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kJustUnderOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
}

/// At the window, with every check passed and the board healthy, the image
/// is confirmed.
// uses-cert: stamp GOLD D869-D38E-9AB5-2AFE
TEST_F(ConfirmCycleTest, HealthyBoardIsConfirmedAtTheWindow)
{
    setHealthy(boot_test::kOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kOneHourMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A window shorter than the approved one is raised to it.
// uses-cert: stamp GOLD ACEF-31D2-4AD2-F791
TEST_F(ConfirmCycleTest, AShorterWindowIsRaisedToTheApprovedOne)
{
    cycle_.emplace(
        boot::ConfirmSources{health_, selfTest_, control_,
                             conditions_.conditions()},
        core::Delay<core::s>{1});
    setHealthy(boot_test::kJustUnderOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Without Wi-Fi the image is never confirmed, however long it runs.
// uses-cert: stamp GOLD 9093-F736-3DA1-D53C
TEST_F(ConfirmCycleTest, WithoutWifiNothingIsConfirmed)
{
    setWifiDown(boot_test::kOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kOneHourMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A check that is not passed at the window blocks the confirmation: a
/// failed check rejects the image, a check that did not run waits.
// uses-cert: stamp GOLD C09A-ADCE-94EB-F7A7
TEST_F(ConfirmCycleTest, EveryCheckMustPassBeforeConfirmation)
{
    for (const auto check : fixtures::kAllChecks) {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(check, boot::CheckResult::NotRun);
        selfTest_.setReport(report);
        setHealthy(boot_test::kOneHourMs);
        stepAt(boot_test::kOneHourMs);
    }
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// A failed check rejects the image at once, even before the window.
// uses-cert: stamp GOLD CE30-CF69-8153-0A96
TEST_F(ConfirmCycleTest, FailedCheckRejectsAtOnce)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot_test::kJustUnderOneHourMs);
    stepAt(boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// A stuck task rejects the image.
// uses-cert: stamp GOLD 9B87-16F4-A9AF-B74C
TEST_F(ConfirmCycleTest, StuckTaskRejectsTheImage)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Once rejected, the cycle does not reject the same image again.
// uses-cert: stamp GOLD 37F2-DB6B-9A2F-1128
TEST_F(ConfirmCycleTest, RejectIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}

/// Once confirmed, the cycle does not confirm the image again.
// uses-cert: stamp GOLD E7FD-7065-875A-AB32
TEST_F(ConfirmCycleTest, ConfirmIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A failed confirmation is reported and retried on the next step.
// uses-cert: stamp GOLD D116-392D-8CEE-C76B
TEST_F(ConfirmCycleTest, FailedConfirmIsReportedAndRetried)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot_test::kOneHourMs);
    control_.failConfirm();
    const auto first = cycle().step(at(boot_test::kOneHourMs));
    EXPECT_FALSE(first.has_value());
    stepAt(boot_test::kOneHourMs + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.confirm"), 2U);
}

/// A rejection that fails on a trial image, with no image to go back to, is
/// reported once and is never tried again in this boot.
// uses-cert: stamp GOLD 0BC6-1978-E131-3ED5
TEST_F(ConfirmCycleTest, AFailedRejectIsTriedOnlyOnceInTheBoot)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Nvs, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    setHealthy(boot_test::kOneHourMs);
    control_.failReject();
    EXPECT_FALSE(cycle().step(at(boot_test::kOneHourMs)).has_value());
    for (auto now = boot_test::kOneHourMs + boot::kConfirmPoll;
         now <= boot_test::kOneHourMs + boot::kRecheckPeriod;
         now = now + boot::kConfirmPoll) {
        EXPECT_TRUE(cycle().step(at(now)).has_value());
    }
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(conditions_.progress.fault(), boot::ConfirmFault::RejectFailed);
}

/// After a failed rejection the image is not confirmed either, also when the
/// fault goes away and every condition is met.
// uses-cert: stamp GOLD 5F5A-EF13-5B56-4E40
TEST_F(ConfirmCycleTest, AfterAFailedRejectNothingIsConfirmed)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    control_.failReject();
    stepAt(boot_test::kOneHourMs);
    setHealthy(boot_test::kOneHourMs + boot::kConfirmPoll);
    stepAt(boot_test::kOneHourMs + boot::kConfirmPoll);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// On a trial image the rejection succeeds at the first attempt, and no
/// failure is published.
// uses-cert: stamp GOLD EFCA-B994-1E38-18D2
TEST_F(ConfirmCycleTest, ARejectThatSucceedsPublishesNoFailure)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    EXPECT_TRUE(cycle().step(at(boot_test::kOneHourMs)).has_value());
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(conditions_.progress.fault(), boot::ConfirmFault::None);
}

/// The checks are read again once per recheck period, not at every confirm
/// poll: a check that was NotRun before the window can change during it.
// uses-cert: stamp GOLD 9022-EE4E-8EE0-F9BB
TEST_F(ConfirmCycleTest, TheChecksAreRecheckedOncePerRecheckPeriod)
{
    setHealthy(core::Delay<core::ms>{0});
    const auto horizon =
        boot::kRecheckPeriod * boot_test::kRecheckedPeriods;
    for (core::Delay<core::ms> now{0}; now < horizon;
         now = now + boot::kConfirmPoll) {
        stepAt(now);
    }
    EXPECT_EQ(selfTest_.rechecks(), boot_test::kRecheckedPeriods);
}

/// Fixture of the three conditions: a healthy board with nothing given yet.
// uses-cert: stamp GOLD 5FB4-F797-ED12-ADB4
class ThreeConditionsTest : public ::testing::Test {
protected:
    /// Every check passed and the board healthy.
    // uses-cert: stamp GOLD 3044-043E-6394-F62C
    ThreeConditionsTest()
    {
        conditions_.stability.record(boot::StableWrite::Recorded);
        health_.setReport(healthAt(core::Delay<core::ms>{0}));
        selfTest_.setReport(fixtures::passedReport());
    }

    /// Runs one step per confirm poll from the first instant up to the last.
    // uses-cert: stamp GOLD 46C3-81EE-0E37-F03B
    void runBetween(core::Delay<core::ms> first, core::Delay<core::ms> last)
    {
        for (auto now = first; now <= last; now = now + boot::kConfirmPoll) {
            static_cast<void>(cycle_.step(at(now)));
        }
    }

    /// Confirmations the control received.
    // uses-cert: stamp GOLD C007-AA8A-87A1-C7B4
    [[nodiscard]] std::size_t confirmations() const
    {
        return log_.countOf("control.confirm");
    }

    /// The status of a POST on the consent route with the body.
    // uses-cert: stamp GOLD 4792-1E10-ADDA-4E8C
    boot::HttpStatus post(const std::string& body)
    {
        boot::ConsentEndpoint endpoint{conditions_.consent,
                                       conditions_.progress};
        return endpoint
            .handle(boot::HttpRequest{boot::HttpMethod::Post,
                                      boot::kConfirmConsentPath, body})
            .status;
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation conditions_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{health_, selfTest_, control_,
                             conditions_.conditions()},
        boot::kConfirmAnalogWindow};
};

/// Everything green for hours, without consent: never confirmed.
// uses-cert: stamp GOLD A62E-84C6-7D40-5E67
TEST_F(ThreeConditionsTest, WithoutConsentNothingIsEverConfirmed)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0},
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// Consent and the hour, with one check not passed: never confirmed.
// uses-cert: stamp GOLD 8E5A-9AB3-B13B-60FC
TEST_F(ThreeConditionsTest, AFailedCheckIsNeverConfirmed)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    selfTest_.setReport(report);
    conditions_.analog.powerOn();
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0},
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
}

/// Consent without the analog domain ever on: never confirmed.
// uses-cert: stamp GOLD 4519-4607-A847-1BB2
TEST_F(ThreeConditionsTest, WithoutAnalogNothingIsConfirmed)
{
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0},
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
}

/// One second short of the hour is not enough; the hour is, once.
// uses-cert: stamp GOLD 6AF6-91D2-CD59-1636
TEST_F(ThreeConditionsTest, TheHourWithConsentAndChecksConfirmsOnce)
{
    conditions_.analog.powerOn();
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0}, boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(confirmations(), 0U);
    runBetween(boot_test::kOneHourMs,
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 1U);
}

/// Going off at 3000 s starts the hour again when the domain returns.
// uses-cert: stamp GOLD DE54-6317-2F5A-C438
TEST_F(ThreeConditionsTest, GoingOffStartsTheHourAgain)
{
    conditions_.analog.powerOn();
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0},
               boot_test::kAnalogDropMs - boot::kConfirmPoll);
    conditions_.analog.powerOff();
    runBetween(boot_test::kAnalogDropMs, boot_test::kAnalogDropMs);
    conditions_.analog.powerOn();
    runBetween(boot_test::kAnalogBackMs,
               boot_test::kRestartedHourMs - boot::kConfirmPoll);
    EXPECT_EQ(confirmations(), 0U);
    runBetween(boot_test::kRestartedHourMs, boot_test::kRestartedHourMs);
    EXPECT_EQ(confirmations(), 1U);
}

/// The hour completed without consent waits; the consent then confirms.
// uses-cert: stamp GOLD C3BB-6DB0-BF69-ED50
TEST_F(ThreeConditionsTest, ALateConsentConfirmsAMatureImage)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
    EXPECT_EQ(confirmations(), 0U);
    static_cast<void>(conditions_.consent.grant());
    runBetween(boot_test::kOneHourMs, boot_test::kOneHourMs);
    EXPECT_EQ(confirmations(), 1U);
}

/// Before the hour the route refuses the consent and stores nothing.
// uses-cert: stamp GOLD 651D-2311-530D-CC32
TEST_F(ThreeConditionsTest, ConsentBeforeTheHourIsRefused)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(post(""), boot::HttpStatus::Conflict);
    EXPECT_EQ(conditions_.consent.writes(), 0U);
}

/// At the hour with a check that did not pass the consent is refused.
// uses-cert: stamp GOLD 8DE6-5490-EB52-8408
TEST_F(ThreeConditionsTest, ConsentWithACheckNotPassedIsRefused)
{
    constexpr auto kNotPassed = std::to_array(
        {boot::CheckResult::NotRun, boot::CheckResult::Failed});
    for (const auto result : kNotPassed) {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Wifi, result);
        selfTest_.setReport(report);
        conditions_.analog.powerOn();
        runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
        EXPECT_EQ(post(""), boot::HttpStatus::Conflict);
    }
    EXPECT_EQ(conditions_.consent.writes(), 0U);
}

/// The domain going off takes the readiness away.
// uses-cert: stamp GOLD A006-48C1-ABBA-2FC5
TEST_F(ThreeConditionsTest, ConsentAfterTheDomainWentOffIsRefused)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
    conditions_.analog.powerOff();
    runBetween(boot_test::kOneHourMs, boot_test::kOneHourMs);
    EXPECT_EQ(post(""), boot::HttpStatus::Conflict);
}

/// A consent given at a matured hour confirms at the next step; after that it
/// cannot be taken back.
// uses-cert: stamp GOLD 1896-A3BB-AE59-3601
TEST_F(ThreeConditionsTest, AfterTheConfirmationAWithdrawalHasNoEffect)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
    EXPECT_EQ(post(""), boot::HttpStatus::Ok);
    runBetween(boot_test::kOneHourMs, boot_test::kOneHourMs);
    EXPECT_EQ(confirmations(), 1U);
    conditions_.image.setState(boot::BootImageState::Valid);
    EXPECT_EQ(post("withheld"), boot::HttpStatus::Conflict);
    EXPECT_EQ(conditions_.consent.consent(), boot::ConfirmConsent::Granted);
}

/// A settled cycle still reads the analog domain: the window shown by the
/// health card does not keep growing after the domain goes off.
// uses-cert: stamp GOLD 12A6-F3BB-9BBC-E878
TEST_F(ThreeConditionsTest, AfterTheConfirmationGoingOffDropsTheWindow)
{
    conditions_.analog.powerOn();
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
    ASSERT_EQ(confirmations(), 1U);
    conditions_.analog.powerOff();
    runBetween(boot_test::kOneHourMs, boot_test::kOneHourMs);
    EXPECT_EQ(conditions_.window.matured(at(boot_test::kOneHourMs)),
              core::Delay<core::s>{0});
}

/// Withdrawn before the next step, the consent confirms nothing.
// uses-cert: stamp GOLD B404-6F9B-0A00-C93F
TEST_F(ThreeConditionsTest, AWithdrawnConsentConfirmsNothing)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kOneHourMs);
    EXPECT_EQ(post(""), boot::HttpStatus::Ok);
    EXPECT_EQ(post("withheld"), boot::HttpStatus::Ok);
    runBetween(boot_test::kOneHourMs,
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
}

/// The site is asked once the short window is matured; its Approved yes is
/// a Trial consent, which still waits for the hour.
// uses-cert: stamp GOLD 37E9-B7B6-2436-A197
TEST_F(ThreeConditionsTest, AnApprovalReadEarlyStillWaitsForTheHour)
{
    conditions_.analog.powerOn();
    conditions_.site.approval.approve();
    runBetween(core::Delay<core::ms>{0}, boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(conditions_.site.approval.reads(), 1U);
    EXPECT_EQ(conditions_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(conditions_.consent.source(), boot::ConsentSource::Site);
    EXPECT_EQ(confirmations(), 0U);
    runBetween(boot_test::kOneHourMs, boot_test::kOneHourMs);
    EXPECT_EQ(confirmations(), 1U);
}

/// A Released yes read at the short window confirms well before the hour.
// uses-cert: stamp GOLD 793B-813E-FE6B-502B
TEST_F(ThreeConditionsTest, AReleaseReadEarlyConfirmsBeforeTheHour)
{
    conditions_.analog.powerOn();
    conditions_.site.approval.release();
    runBetween(core::Delay<core::ms>{0}, boot_test::kHalfHourMs);
    EXPECT_EQ(confirmations(), 1U);
}
