// uses-cert: stamp-file GOLD 1070-1938-A924-AC2B
/// @file
/// Host tests of the confirm cycle on an image already confirmed: it is never
/// rejected nor confirmed again, and a missing check is only told.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/self_test_report.hpp"
#include "fake_confirmation.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Whether every supervised task still runs.
enum class Tasks { Alive, Stuck };

}  // namespace

/// Fixture: a healthy board with the consent given and the analog domain on;
/// the image is on trial until a test confirms it.
// uses-cert: stamp GOLD 4403-560B-206F-6142
class ConfirmedImageTest : public ::testing::Test {
protected:
    /// Healthy at the hour, with every check passed.
    // uses-cert: stamp GOLD 6657-00FF-C6AA-300E
    ConfirmedImageTest()
    {
        board_.stability.record(boot::StableWrite::Recorded);
        board_.arrange(at(core::Delay<core::ms>{0}));
        selfTest_.setReport(fixtures::passedReport());
        setTasks(Tasks::Alive);
    }

    /// Health at the hour, with the supervised tasks as given.
    // uses-cert: stamp GOLD 9F25-2D59-48F1-BB37
    void setTasks(Tasks tasks)
    {
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{
            at(boot_test::kOneHourMs), true, true, tasks == Tasks::Stuck,
            boot::HistoryHealth::Ok};
        health_.setReport(report);
    }

    /// Every check passed but the given one, which failed.
    // uses-cert: stamp GOLD 53DE-EA39-AF52-A142
    void fail(boot::CheckId check)
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(check, boot::CheckResult::Failed);
        selfTest_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD FDCE-CBE1-0384-F96A
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle_.step(at(now)));
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{health_, selfTest_, control_,
                             board_.conditions(), board_.switchNote},
        boot::kConfirmAnalogWindow};
};

/// A trial image that left a Required check out is rejected, once.
// uses-cert: stamp GOLD AE75-302A-50F5-3BE3
TEST_F(ConfirmedImageTest, ATrialImageMissingARequiredCheckIsRejected)
{
    fail(boot::CheckId::Peripherals);
    stepAt(core::Delay<core::ms>{0});
    stepAt(boot::kConfirmPoll);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::MissingRequired);
}

/// A confirmed image is never rejected: the missing check is only told.
// uses-cert: stamp GOLD 3C5C-0CD3-3707-B326
TEST_F(ConfirmedImageTest, AMissingRequiredCheckIsOnlyTold)
{
    board_.image.setState(boot::BootImageState::Valid);
    fail(boot::CheckId::Peripherals);
    for (core::Delay<core::ms> now{0}; now <= boot::kRecheckPeriod;
         now = now + boot::kConfirmPoll) {
        EXPECT_TRUE(cycle_.step(at(now)).has_value());
    }
    stepAt(boot_test::kOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::MissingRequired);
}

/// Nor is it rejected for a stuck task or for any other failed check.
// uses-cert: stamp GOLD 2050-DE67-6D39-A60C
TEST_F(ConfirmedImageTest, NoFaultRejectsIt)
{
    board_.image.setState(boot::BootImageState::Valid);
    fail(boot::CheckId::Nvs);
    setTasks(Tasks::Stuck);
    stepAt(boot_test::kOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::None);
}

/// It is not confirmed again either, with every condition met.
// uses-cert: stamp GOLD F815-6DA2-6CA6-A3B0
TEST_F(ConfirmedImageTest, ItIsNotConfirmedAgain)
{
    board_.image.setState(boot::BootImageState::Valid);
    stepAt(boot_test::kOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
}
