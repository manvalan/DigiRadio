// uses-cert: stamp-file GOLD ACDE-40A4-FA7B-58EF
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

/// A rejection that succeeds: the board is quiet before the image is left.
const std::vector<std::string> kQuietRejection{
    "quiet.mute", "quiet.analogOff", "note.record.6", "control.reject"};

/// The restart, in the order it must be made after the failed rejection:
/// the restart quiets the board again on its own.
const std::vector<std::string> kOrderedRestart{
    "quiet.mute",     "quiet.analogOff", "note.record.6",
    "control.reject", "quiet.mute",      "quiet.analogOff",
    "note.record",    "control.restart"};

}  // namespace

/// Fixture: an image on trial with a missing Required check, so that the
/// first step rejects it.
// uses-cert: stamp GOLD 6444-70DF-EDF5-4B86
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
    // uses-cert: stamp GOLD B7AF-591F-0FDB-DB77
    void boot()
    {
        boot::ConfirmCycle cycle{
            boot::ConfirmSources{health_, selfTest_, control_,
                                 board_.conditions(), note_},
            boot::kConfirmAnalogWindow};
        static_cast<void>(cycle.step(at(core::Delay<core::ms>{0})));
        static_cast<void>(cycle.step(at(boot::kConfirmPoll)));
    }

    fakes::CallLog log_;
    fakes::FakeSafeSwitchNote note_{log_};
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
// uses-cert: stamp GOLD 7D9C-2F57-2C1D-0F7D
TEST_F(RejectRestartTest, ANotedRestartIsNotMadeAgain)
{
    control_.failReject();
    boot();
    boot();
    std::vector<std::string> expected{kOrderedRestart};
    expected.insert(expected.end(), kQuietRejection.begin(),
                    kQuietRejection.end());
    EXPECT_EQ(log_.calls(), expected);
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

/// A rejection that succeeds reboots by itself: the output is muted and the
/// analog domain off before it, and no restart is asked.
// uses-cert: stamp GOLD 1F74-DC75-7CF0-FD9C
TEST_F(RejectRestartTest, ASuccessfulRejectionAsksForNoRestart)
{
    boot();
    EXPECT_EQ(log_.calls(), kQuietRejection);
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

/// The rejection is noted before it is made, which reboots from inside.
// uses-cert: stamp GOLD 5AEB-B513-AA46-DE94
TEST_F(RejectRestartTest, ARejectionIsNoted)
{
    boot();
    EXPECT_EQ(note_.held, boot::SafeSwitchReason::Rejected);
}

// uses-cert: stamp GOLD 3DC7-6195-A883-28FA
TEST_F(RejectRestartTest, ANoteThatCannotBeWrittenStopsNoRejection)
{
    note_.broken = true;
    boot();
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}
