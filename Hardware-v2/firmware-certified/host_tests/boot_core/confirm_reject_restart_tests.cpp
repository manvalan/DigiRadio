// uses-cert: stamp-file GOLD C6A9-7A51-48F0-12DB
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
// uses-cert: stamp GOLD 944E-08C8-E735-42E4
class RejectRestartTest : public ::testing::Test {
protected:
    /// Healthy board at the start of its boot, peripherals failed.
    // uses-cert: stamp GOLD ED65-B1F3-BDA7-946E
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
    // uses-cert: stamp GOLD 0B50-C15D-E330-FF3B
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
// uses-cert: stamp GOLD B6A8-F635-5C0E-9597
TEST_F(RejectRestartTest, AFailedRejectionRestartsOnceInOrder)
{
    control_.failReject();
    boot();
    EXPECT_EQ(log_.calls(), kOrderedRestart);
}

/// With the restart already noted there is none, and the fault is told.
// uses-cert: stamp GOLD 173D-E469-CE65-47F4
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
// uses-cert: stamp GOLD 4BF6-068B-ED14-17FE
TEST_F(RejectRestartTest, AValidImageIsNeverRejectedNorRestarted)
{
    control_.failReject();
    board_.image.setState(boot::BootImageState::Valid);
    boot();
    EXPECT_TRUE(log_.calls().empty());
}

/// A rejection that succeeds reboots by itself: no restart is asked.
// uses-cert: stamp GOLD 291C-8453-265D-D92B
TEST_F(RejectRestartTest, ASuccessfulRejectionAsksForNoRestart)
{
    boot();
    EXPECT_EQ(log_.calls(), std::vector<std::string>{"control.reject"});
}

/// The restart itself refuses every image that is not on trial.
// uses-cert: stamp GOLD B548-7928-11F1-CD09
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
// uses-cert: stamp GOLD B5E8-1022-4679-9D88
TEST_F(RejectRestartTest, AnUnreadableNoteMeansNoRestart)
{
    board_.rejection.note.failRead();
    board_.rejection.restart.restartOnce(control_);
    EXPECT_TRUE(log_.calls().empty());
}

/// Nor is one made when the note cannot be written.
// uses-cert: stamp GOLD 216E-A665-A604-EA5A
TEST_F(RejectRestartTest, AnUnwrittenNoteMeansNoRestart)
{
    board_.rejection.note.failWrite();
    board_.rejection.restart.restartOnce(control_);
    EXPECT_EQ(log_.countOf("note.record"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}
