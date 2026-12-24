// uses-cert: stamp-file GOLD BE97-200E-9F3B-4EC8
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
// uses-cert: stamp GOLD 42A7-E0A9-515A-DBEA
class ConfirmedImageTest : public ::testing::Test {
protected:
    /// Healthy at the hour, with every check passed.
    // uses-cert: stamp GOLD 50E4-68BF-C738-2754
    ConfirmedImageTest()
    {
        board_.stability.record(boot::StableWrite::Recorded);
        board_.arrange(at(core::Delay<core::ms>{0}));
        selfTest_.setReport(fixtures::passedReport());
        setTasks(Tasks::Alive);
    }

    /// Health at the hour, with the supervised tasks as given.
    // uses-cert: stamp GOLD 7F9A-F7AB-ACA2-FC8C
    void setTasks(Tasks tasks)
    {
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{
            at(boot_test::kOneHourMs), true, true, tasks == Tasks::Stuck,
            boot::HistoryHealth::Ok};
        health_.setReport(report);
    }

    /// Every check passed but the given one, which failed.
    // uses-cert: stamp GOLD 3CE6-A9B5-8876-1AF1
    void fail(boot::CheckId check)
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(check, boot::CheckResult::Failed);
        selfTest_.setReport(report);
    }

    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD 331E-52F7-1BC3-9710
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
                             board_.conditions()},
        boot::kConfirmAnalogWindow};
};

/// A trial image that left a Required check out is rejected, once.
// uses-cert: stamp GOLD 651B-9E37-65C2-8BEA
TEST_F(ConfirmedImageTest, ATrialImageMissingARequiredCheckIsRejected)
{
    fail(boot::CheckId::Peripherals);
    stepAt(core::Delay<core::ms>{0});
    stepAt(boot::kConfirmPoll);
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::MissingRequired);
}

/// A confirmed image is never rejected: the missing check is only told.
// uses-cert: stamp GOLD EAB9-891A-9B19-FC60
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
// uses-cert: stamp GOLD 91BE-0112-470D-EE8B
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
// uses-cert: stamp GOLD B704-D209-6BA5-1DBD
TEST_F(ConfirmedImageTest, ItIsNotConfirmedAgain)
{
    board_.image.setState(boot::BootImageState::Valid);
    stepAt(boot_test::kOneHourMs);
    EXPECT_TRUE(log_.calls().empty());
}
