// uses-cert: stamp-file GOLD CD0D-5904-2D84-23F4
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
// uses-cert: stamp GOLD FC89-36D0-FC63-E3EF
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
// uses-cert: stamp GOLD 6E73-D88E-4272-9029
class ConfirmCycleTest : public ::testing::Test {
protected:
    /// The analog domain is on since the boot and the consent is given.
    // uses-cert: stamp GOLD DF6B-E356-02F0-D25A
    ConfirmCycleTest()
    {
        conditions_.stability.record(boot::StableWrite::Recorded);
        conditions_.arrange(at(core::Delay<core::ms>{0}));
    }

    /// Sets the health the sources report, at the given uptime.
    // uses-cert: stamp GOLD 0F3C-5189-D6E4-1BAF
    void setHealthy(core::Delay<core::ms> uptime)
    {
        health_.setReport(healthAt(uptime));
    }

    /// Sets a board whose Wi-Fi link is down, at the given uptime.
    // uses-cert: stamp GOLD DC32-AEE5-35AF-2C56
    void setWifiDown(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.wifiConnected = false;
        health_.setReport(report);
    }

    /// Sets a board with a supervised task that has stopped, at the uptime.
    // uses-cert: stamp GOLD A00E-6E65-85F8-0F11
    void setTaskStuck(core::Delay<core::ms> uptime)
    {
        boot::HealthReport report = healthAt(uptime);
        report.snapshot.taskStuck = true;
        health_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD B5BC-33EF-7377-1EE7
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle().step(at(now)));
    }

    /// Cycle over the fixture's sources, with the approved window.
    // uses-cert: stamp GOLD C833-F55E-7093-55BF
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
                             conditions_.conditions(), conditions_.switchNote},
        boot::kConfirmAnalogWindow};
};

/// Before the stability window nothing is confirmed or rejected.
// uses-cert: stamp GOLD 54C2-1762-8C49-26EE
TEST_F(ConfirmCycleTest, BeforeTheWindowNothingHappens)
{
    setHealthy(boot_test::kJustUnderOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kJustUnderOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
}

/// At the window, with every check passed and the board healthy, the image
/// is confirmed.
// uses-cert: stamp GOLD 3983-58ED-ACE3-D81A
TEST_F(ConfirmCycleTest, HealthyBoardIsConfirmedAtTheWindow)
{
    setHealthy(boot_test::kOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kOneHourMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A window shorter than the approved one is raised to it.
// uses-cert: stamp GOLD 7FC2-3423-94B0-0802
TEST_F(ConfirmCycleTest, AShorterWindowIsRaisedToTheApprovedOne)
{
    cycle_.emplace(
        boot::ConfirmSources{health_, selfTest_, control_,
                             conditions_.conditions(), conditions_.switchNote},
        core::Delay<core::s>{1});
    setHealthy(boot_test::kJustUnderOneHourMs);
    selfTest_.setReport(fixtures::passedReport());
    stepAt(boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Without Wi-Fi the image is never confirmed, however long it runs.
// uses-cert: stamp GOLD B0B4-2661-90DA-B746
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
// uses-cert: stamp GOLD ECA1-218D-A58E-914F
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
// uses-cert: stamp GOLD F6F1-500A-A9A6-12A9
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
// uses-cert: stamp GOLD 0820-EEC2-BB35-F0A1
TEST_F(ConfirmCycleTest, StuckTaskRejectsTheImage)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// Once rejected, the cycle does not reject the same image again.
// uses-cert: stamp GOLD 4263-B322-699C-E3AB
TEST_F(ConfirmCycleTest, RejectIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setTaskStuck(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}

/// Once confirmed, the cycle does not confirm the image again.
// uses-cert: stamp GOLD 67DA-FCBC-3B96-006F
TEST_F(ConfirmCycleTest, ConfirmIsSentOnlyOnce)
{
    selfTest_.setReport(fixtures::passedReport());
    setHealthy(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs);
    stepAt(boot_test::kOneHourMs + core::Delay<core::ms>{1});
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// A failed confirmation is reported and retried on the next step.
// uses-cert: stamp GOLD 9672-36F5-BCBC-5686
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
// uses-cert: stamp GOLD 318E-9DCC-C049-CBF2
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
// uses-cert: stamp GOLD 58CB-3FB4-4EAE-063D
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
// uses-cert: stamp GOLD 7F43-0BB2-B740-62DC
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
// uses-cert: stamp GOLD EEBE-5907-A996-64AB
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
// uses-cert: stamp GOLD 0DCD-F3CA-B13E-DDA5
class ThreeConditionsTest : public ::testing::Test {
protected:
    /// Every check passed and the board healthy.
    // uses-cert: stamp GOLD DB0C-E018-373B-F869
    ThreeConditionsTest()
    {
        conditions_.stability.record(boot::StableWrite::Recorded);
        health_.setReport(healthAt(core::Delay<core::ms>{0}));
        selfTest_.setReport(fixtures::passedReport());
    }

    /// Runs one step per confirm poll from the first instant up to the last.
    // uses-cert: stamp GOLD E1CB-EDA0-0F78-6E7A
    void runBetween(core::Delay<core::ms> first, core::Delay<core::ms> last)
    {
        for (auto now = first; now <= last; now = now + boot::kConfirmPoll) {
            static_cast<void>(cycle_.step(at(now)));
        }
    }

    /// Confirmations the control received.
    // uses-cert: stamp GOLD 71E7-E505-CBDE-B541
    [[nodiscard]] std::size_t confirmations() const
    {
        return log_.countOf("control.confirm");
    }

    /// The status of a POST on the consent route with the body.
    // uses-cert: stamp GOLD C117-3B35-4053-E485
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
                             conditions_.conditions(), conditions_.switchNote},
        boot::kConfirmAnalogWindow};
};

/// Everything green for hours, without consent: never confirmed.
// uses-cert: stamp GOLD A569-0DFC-3520-F9EA
TEST_F(ThreeConditionsTest, WithoutConsentNothingIsEverConfirmed)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0},
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// Consent and the hour, with one check not passed: never confirmed.
// uses-cert: stamp GOLD D0A2-57EE-6994-F4F3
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
// uses-cert: stamp GOLD 3B53-9FAC-718D-842A
TEST_F(ThreeConditionsTest, WithoutAnalogNothingIsConfirmed)
{
    static_cast<void>(conditions_.consent.grant());
    runBetween(core::Delay<core::ms>{0},
               boot_test::kOneHourMs * boot_test::kManyHours);
    EXPECT_EQ(confirmations(), 0U);
}

/// One second short of the hour is not enough; the hour is, once.
// uses-cert: stamp GOLD 95C2-90DC-2180-3177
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
// uses-cert: stamp GOLD 6766-6755-6D20-5C17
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
// uses-cert: stamp GOLD A098-27BA-267D-5270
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
// uses-cert: stamp GOLD 7122-07DC-26E6-BF6C
TEST_F(ThreeConditionsTest, ConsentBeforeTheHourIsRefused)
{
    conditions_.analog.powerOn();
    runBetween(core::Delay<core::ms>{0}, boot_test::kJustUnderOneHourMs);
    EXPECT_EQ(post(""), boot::HttpStatus::Conflict);
    EXPECT_EQ(conditions_.consent.writes(), 0U);
}

/// At the hour with a check that did not pass the consent is refused.
// uses-cert: stamp GOLD 18EC-8CAA-013F-1D65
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
// uses-cert: stamp GOLD CB7D-5ADA-0207-8720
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
// uses-cert: stamp GOLD D5E2-F775-E6AA-5E93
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
// uses-cert: stamp GOLD D7E9-AD4C-EA43-F7B5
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
// uses-cert: stamp GOLD E315-40FB-6C32-85E3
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
// uses-cert: stamp GOLD 4ADE-9EA6-D76E-C416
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
// uses-cert: stamp GOLD 9777-CB6B-AC64-6C7A
TEST_F(ThreeConditionsTest, AReleaseReadEarlyConfirmsBeforeTheHour)
{
    conditions_.analog.powerOn();
    conditions_.site.approval.release();
    runBetween(core::Delay<core::ms>{0}, boot_test::kHalfHourMs);
    EXPECT_EQ(confirmations(), 1U);
}
