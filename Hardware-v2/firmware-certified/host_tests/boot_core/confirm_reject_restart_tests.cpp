// uses-cert: stamp-file GOLD 677B-CEC4-C8F3-B215
/// @file
/// Host tests of the one restart of a trial image whose rejection failed.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/reject_restart.hpp"
#include "boot/self_test_report.hpp"
#include "fake_confirmation.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// The restart, in the order it must be made after the failed rejection.
const std::vector<std::string> kOrderedRestart{
    "control.reject", "quiet.mute", "quiet.analogOff", "note.record",
    "control.restart"};

}  // namespace

/// Fixture: an image on trial with a missing Required check, so that the
/// first step rejects it.
// uses-cert: stamp GOLD 3566-1013-3801-7D74
class RejectRestartTest : public ::testing::Test {
protected:
    /// Healthy board at the start of its boot, peripherals failed.
    // uses-cert: stamp GOLD 80D5-6A49-97CC-3CB5
    RejectRestartTest()
    {
        board_.stability.record(boot::StableWrite::Recorded);
        board_.arrange(at(core::Delay<core::ms>{0}));
        board_.rejection.logTo(log_);
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Peripherals, boot::CheckResult::Failed);
        selfTest_.setReport(report);
    }

    /// One boot: a new cycle over the same board, stepped twice.
    // uses-cert: stamp GOLD 1C6C-8951-7C85-20CC
    void boot()
    {
        boot::ConfirmCycle cycle{
            boot::ConfirmSources{health_, selfTest_, control_,
                                 board_.conditions()},
            boot::kConfirmAnalogWindow};
        static_cast<void>(cycle.step(at(core::Delay<core::ms>{0})));
        static_cast<void>(cycle.step(at(boot::kConfirmPoll)));
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
};

/// A rejection that fails asks for one restart, quiet and noted first.
// uses-cert: stamp GOLD 27BC-800D-0011-2426
TEST_F(RejectRestartTest, AFailedRejectionRestartsOnceInOrder)
{
    control_.failReject();
    boot();
    EXPECT_EQ(log_.calls(), kOrderedRestart);
}

/// With the restart already noted there is none, and the fault is told.
// uses-cert: stamp GOLD BF31-860F-9891-B56B
TEST_F(RejectRestartTest, ANotedRestartIsNotMadeAgain)
{
    control_.failReject();
    boot();
    boot();
    EXPECT_EQ(log_.countOf("control.reject"), 2U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(log_.countOf("quiet.mute"), 1U);
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::RejectFailed);
}

/// A Valid image is never rejected nor restarted.
// uses-cert: stamp GOLD 86B1-099B-3E0A-DB14
TEST_F(RejectRestartTest, AValidImageIsNeverRejectedNorRestarted)
{
    control_.failReject();
    board_.image.setState(boot::BootImageState::Valid);
    boot();
    EXPECT_TRUE(log_.calls().empty());
}

/// A rejection that succeeds reboots by itself: no restart is asked.
// uses-cert: stamp GOLD CB0E-3AE4-A468-CC58
TEST_F(RejectRestartTest, ASuccessfulRejectionAsksForNoRestart)
{
    boot();
    EXPECT_EQ(log_.calls(), std::vector<std::string>{"control.reject"});
}

/// The restart itself refuses every image that is not on trial.
// uses-cert: stamp GOLD 60F6-E905-2098-CF02
TEST_F(RejectRestartTest, OnlyATrialImageIsRestarted)
{
    for (const auto state : {boot::BootImageState::Valid,
                             boot::BootImageState::Other}) {
        board_.image.setState(state);
        board_.rejection.restart.restartOnce(control_);
    }
    EXPECT_TRUE(log_.calls().empty());
}

/// A note that cannot be read could not count the restarts: none is made.
// uses-cert: stamp GOLD 9EB5-7C4D-1AC2-CF30
TEST_F(RejectRestartTest, AnUnreadableNoteMeansNoRestart)
{
    board_.rejection.note.failRead();
    board_.rejection.restart.restartOnce(control_);
    EXPECT_TRUE(log_.calls().empty());
}

/// Nor is one made when the note cannot be written.
// uses-cert: stamp GOLD 1EB8-7C60-B25A-C964
TEST_F(RejectRestartTest, AnUnwrittenNoteMeansNoRestart)
{
    board_.rejection.note.failWrite();
    board_.rejection.restart.restartOnce(control_);
    EXPECT_EQ(log_.countOf("note.record"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}
