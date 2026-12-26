// uses-cert: stamp-file GOLD 816E-3ECB-EAC8-C6E2
/// @file
/// Host tests of the idle switch-off while the installer holds the flash.

#include <gtest/gtest.h>

#include "idle_rig.hpp"
#include "power/listening_constants.hpp"

namespace {

using namespace idle_test;

}  // namespace

// The keeper does not stop for the busy flash: during the download, when
// the analog may still be on, the idle switch-off runs as at rest, and the
// cause stays the one of the cut.
// uses-cert: stamp GOLD A431-855E-98D4-9879
TEST(IdleInstall, TheDownloadDoesNotHoldTheSwitchOffBack)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.rounds(kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Idle);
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

// The stop is muting across one long round: the cause is still the person's.
// uses-cert: stamp GOLD 7771-F55C-4C1F-F5B6
TEST(IdleInstall, APersonOffDuringTheDownloadStaysAPerson)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.nextRound();
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    rig.nextRound();

    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Person);
}

// uses-cert: stamp GOLD 664C-5845-5F81-F76E
TEST(IdleInstall, AnUnnamedOffDuringTheDownloadIsTheUpdate)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.nextRound();
    ASSERT_TRUE(rig.domain.power.gate.shutDown());
    rig.nextRound();

    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Ota);
}

// The battery wins over a noted cause, and is named at one round only.
// uses-cert: stamp GOLD 111C-BC16-CE43-C917
TEST(IdleInstall, BatteryStillWinsOverANotedOff)
{
    InstallIdleRig rig;
    playing(rig);
    rig.nextRound();
    rig.domain.battery.note(power::BatteryState::Critical);
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));
    rig.quiet.note(OffCause::Person);
    rig.nextRound();
    const composition::OffCount named = rig.quiet.offs();
    rig.nextRound();

    EXPECT_EQ(rig.quiet.lastOff(), OffCause::BatteryCritical);
    EXPECT_EQ(rig.quiet.offs(), named);
}

// uses-cert: stamp GOLD 8453-390F-2A95-9466
TEST(IdleInstall, BoardRoundsKeepIdle)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    for (Ms time = kBoardRound; time <= power::kIdleOffDelay + kFewRounds;
         time = time + kBoardRound) {
        rig.quiet.tick(core::Instant<core::ms>{time});
        rig.busyKeeper.tick(core::Instant<core::ms>{time});
    }

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Idle);
}

// A stop the keeper saw muting is not taken for a later, unnamed one.
// uses-cert: stamp GOLD 7033-B182-7ABF-B93E
TEST(IdleInstall, AnUnnamedOffAfterAPersonOffIsStillTheUpdate)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.nextRound();
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    rig.busyKeeper.tick(kStop);
    rig.nextRound();
    rig.nextRound();
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Person);
    rig.lock.release();
    ASSERT_TRUE(rig.play(kStation));
    rig.nextRound();
    rig.lock.announce();
    ASSERT_TRUE(rig.domain.power.gate.shutDown());
    rig.nextRound();

    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Ota);
}
