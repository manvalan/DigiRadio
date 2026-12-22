// uses-cert: stamp-file GOLD 0E31-2467-B8C8-CCDC
/// @file
/// Tests of the commands of a sleep: which ones, in which order.
#include <gtest/gtest.h>

#include "sleep_fakes.hpp"

namespace {

using namespace svc_test;
using svc::SilenceOutcome;
using svc::SleepOutputError;
using Commands = std::vector<Command>;

/// The volume set back to the choice of the listener.
constexpr Command kRestore{Order::Volume, kQuietChoice};

// uses-cert: stamp GOLD EE45-25D2-4E92-358B
TEST(SleepOutput, FadesFromTheVolumeChosenNow)
{
    OutputRig rig;
    EXPECT_TRUE(rig.output.fade(kHalfProgress));
    EXPECT_EQ(rig.taken(), (Commands{{Order::Volume, kQuietAtHalf}}));
    rig.choose(kFlatChoice);
    EXPECT_TRUE(rig.output.fade(kHalfProgress));
    EXPECT_EQ(rig.taken(), (Commands{{Order::Volume, kFlatAtHalf}}));
    EXPECT_EQ(rig.memory.current().volume(), kFlatChoice);
}

// uses-cert: stamp GOLD D18C-5A6F-0B45-DAAC
TEST(SleepOutput, EntersStandbyBeforeItRestoresTheVolume)
{
    OutputRig rig;
    EXPECT_EQ(rig.output.silence(), SilenceOutcome::Silenced);
    EXPECT_EQ(rig.taken(), (Commands{kEnter, kRestore}));
}

// uses-cert: stamp GOLD 2F56-60FC-9776-30CA
TEST(SleepOutput, KeepsTheFadedVolumeWhenStandbyFails)
{
    OutputRig rig;
    rig.board.state().enterFailures = 1;
    EXPECT_EQ(rig.output.silence().error(), SleepOutputError::StandbyFailed);
    EXPECT_EQ(rig.taken(), (Commands{kEnter}));
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.silence().error(), SleepOutputError::VolumeFailed);
}

// uses-cert: stamp GOLD 7424-1B47-2AFD-347E
TEST(SleepOutput, RestoresTheVolumeWhileStillMutedThenWakes)
{
    OutputRig rig;
    EXPECT_TRUE(rig.output.resume());
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD FE0E-6C6C-DD37-A17E
TEST(SleepOutput, DoesNotWakeWithTheWrongVolume)
{
    OutputRig rig;
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.resume().error(), SleepOutputError::VolumeFailed);
    EXPECT_EQ(rig.taken(), (Commands{kRestore}));
    rig.board.state().leaveFailures = 1;
    EXPECT_EQ(rig.output.resume().error(), SleepOutputError::StandbyFailed);
}

// uses-cert: stamp GOLD 12AA-3EAC-4C29-E93A
TEST(SleepOutput, GivesNoCommandWithTheAnalogSupplyOff)
{
    OutputRig rig;
    rig.board.state().analogOn = false;
    EXPECT_FALSE(rig.output.powered());
    EXPECT_TRUE(rig.output.fade(kHalfProgress));
    EXPECT_EQ(rig.output.silence(), SilenceOutcome::AnalogOff);
    EXPECT_TRUE(rig.output.resume());
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 88E2-C48B-8EF5-EE52
TEST(SleepOutput, ReportsAFailedFadeStep)
{
    OutputRig rig;
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.fade(kHalfProgress).error(),
              SleepOutputError::VolumeFailed);
}

}  // namespace
