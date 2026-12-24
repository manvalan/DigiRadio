// uses-cert: stamp-file GOLD 8182-FCEE-B485-32DB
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

// uses-cert: stamp GOLD 3CA2-12A8-4357-9485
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

// uses-cert: stamp GOLD 5116-9FB9-6158-2F76
TEST(SleepOutput, EntersStandbyBeforeItRestoresTheVolume)
{
    OutputRig rig;
    EXPECT_EQ(rig.output.silence(), SilenceOutcome::Silenced);
    EXPECT_EQ(rig.taken(), (Commands{kEnter, kRestore}));
}

// uses-cert: stamp GOLD D351-4E38-F6CC-3BE3
TEST(SleepOutput, KeepsTheFadedVolumeWhenStandbyFails)
{
    OutputRig rig;
    rig.board.state().enterFailures = 1;
    EXPECT_EQ(rig.output.silence().error(), SleepOutputError::StandbyFailed);
    EXPECT_EQ(rig.taken(), (Commands{kEnter}));
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.silence().error(), SleepOutputError::VolumeFailed);
}

// uses-cert: stamp GOLD 46C6-C19B-66B9-9F09
TEST(SleepOutput, RestoresTheVolumeWhileStillMutedThenWakes)
{
    OutputRig rig;
    EXPECT_TRUE(rig.output.resume());
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD E78D-E069-8898-0E8E
TEST(SleepOutput, DoesNotWakeWithTheWrongVolume)
{
    OutputRig rig;
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.resume().error(), SleepOutputError::VolumeFailed);
    EXPECT_EQ(rig.taken(), (Commands{kRestore}));
    rig.board.state().leaveFailures = 1;
    EXPECT_EQ(rig.output.resume().error(), SleepOutputError::StandbyFailed);
}

// uses-cert: stamp GOLD C8E3-5B1B-616D-1FF2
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

// uses-cert: stamp GOLD 2406-ACB9-C459-8E19
TEST(SleepOutput, ReportsAFailedFadeStep)
{
    OutputRig rig;
    rig.board.state().volumeFailures = 1;
    EXPECT_EQ(rig.output.fade(kHalfProgress).error(),
              SleepOutputError::VolumeFailed);
}

}  // namespace
