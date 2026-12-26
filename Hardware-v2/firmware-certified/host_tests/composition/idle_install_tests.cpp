// uses-cert: stamp-file GOLD 8DF8-A234-DD54-3733
/// @file
/// Host tests of the idle switch-off while the installer holds the flash.

#include <gtest/gtest.h>

#include "idle_rig.hpp"
#include "power/listening_constants.hpp"

namespace {

using namespace idle_test;

}  // namespace

// The keeper does not stop for the busy flash: during the download, when
// the analog may still be on, the idle switch-off runs as at rest. The
// round after the cut reads a busy flash and gives the update as cause.
// uses-cert: stamp GOLD 5EB7-1B4F-F6EF-0915
TEST(IdleInstall, TheDownloadDoesNotHoldTheSwitchOffBack)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.rounds(kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Ota);
    EXPECT_TRUE(rig.busy.inProgress());
}

// While the installer holds the slot the analog cannot come on, so there is
// nothing to switch off; once it is free the rule acts as before.
// uses-cert: stamp GOLD E412-C4EC-104D-05BA
TEST(IdleInstall, NothingToSwitchOffUntilTheClaimIsFree)
{
    InstallIdleRig rig;
    rig.control.log = &rig.log;
    feed(rig, power::InputSource::None);
    rig.lock.take();
    EXPECT_FALSE(rig.play(kStation));
    rig.rounds(kRound, power::kIdleOffDelay + kFewRounds);
    EXPECT_EQ(count(rig.log, "off"), 0);

    rig.lock.release();
    playing(rig);
    const Ms from = power::kIdleOffDelay + kFewRounds + kRound;
    rig.rounds(from, from + power::kIdleOffDelay + kFewRounds);
    EXPECT_EQ(count(rig.log, "off"), 1);
}
