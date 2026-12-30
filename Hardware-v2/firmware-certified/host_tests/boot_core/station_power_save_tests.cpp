// uses-cert: stamp-file GOLD 89D9-3084-9BC3-D11B
/// @file
/// Host tests of the sleep the Wi-Fi station holds on each supply (R2b in
/// elementi/rete-lenta-scheda1.md).

#include <optional>

#include <gtest/gtest.h>

#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"

#include "fake_station_power_save.hpp"

namespace {

using boot::StationPowerSave;
using boot::SupplyKind;
using power_save_test::Asked;
using power_save_test::FakeStation;

/// A follower over a fake station.
// uses-cert: stamp GOLD 51EB-4A5D-8FF7-4A08
struct FollowerRig {
    /// The station.
    FakeStation station;
    /// The follower under test.
    boot::PowerSaveFollower follower{station};
};

}  // namespace

/// On an external supply the radio stays awake: the modem sleep held the
/// packets for seconds on a slow mesh (R2).
// uses-cert: stamp GOLD 3ABA-269B-A365-654E
TEST(StationPowerSavePolicy, AnExternalSupplyKeepsTheRadioAwake)
{
    EXPECT_EQ(boot::wantedPowerSave(SupplyKind::External),
              StationPowerSave::None);
}

/// On battery the radio takes the modem sleep of the driver.
// uses-cert: stamp GOLD A705-62B9-7C24-20A5
TEST(StationPowerSavePolicy, TheBatteryTakesTheModemSleep)
{
    EXPECT_EQ(boot::wantedPowerSave(SupplyKind::Battery),
              StationPowerSave::MinModem);
}

/// A supply not read is taken as the battery: the start of the radio,
/// before VBUS is read, asks the modem sleep.
// uses-cert: stamp GOLD A560-99EE-90AA-EA4B
TEST(StationPowerSavePolicy, AnUnreadSupplyTakesTheModemSleep)
{
    EXPECT_EQ(boot::wantedPowerSave(std::nullopt),
              StationPowerSave::MinModem);
}

/// The radio starts in the modem sleep: VBUS is not read yet.
// uses-cert: stamp GOLD 51E7-7744-B832-8258
TEST(StationPowerSavePolicy, TheRadioStartsInTheModemSleep)
{
    EXPECT_EQ(boot::startPowerSave(), StationPowerSave::MinModem);
}

/// The first look asks the sleep once; looks that see the same supply ask
/// nothing more.
// uses-cert: stamp GOLD 4489-5D36-AECA-22F6
TEST(PowerSaveFollower, AChangeAsksOnceAndTheSameSupplyNothingMore)
{
    FollowerRig rig;
    rig.follower.follow(SupplyKind::External);
    rig.follower.follow(SupplyKind::External);
    rig.follower.follow(SupplyKind::External);
    EXPECT_EQ(rig.station.asked, Asked{StationPowerSave::None});
}

/// A supply that changes but wants the same sleep asks nothing more.
// uses-cert: stamp GOLD 7415-027D-A934-7EDF
TEST(PowerSaveFollower, TheSameWantedSleepAsksNothingMore)
{
    FollowerRig rig;
    rig.follower.follow(SupplyKind::Battery);
    rig.follower.follow(std::nullopt);
    EXPECT_EQ(rig.station.asked, Asked{StationPowerSave::MinModem});
}

/// A refused sleep is asked again at the next look, and only until taken.
// uses-cert: stamp GOLD 854F-C4F7-1F88-771B
TEST(PowerSaveFollower, ARefusalIsAskedAgainAtTheNextLook)
{
    FollowerRig rig;
    rig.station.refusing = true;
    rig.follower.follow(SupplyKind::External);
    rig.station.refusing = false;
    rig.follower.follow(SupplyKind::External);
    rig.follower.follow(SupplyKind::External);
    EXPECT_EQ(rig.station.asked,
              (Asked{StationPowerSave::None, StationPowerSave::None}));
}

/// VBUS present, then absent, then present again: awake, modem sleep,
/// awake, each asked once.
// uses-cert: stamp GOLD 0E72-E316-1D0D-44F9
TEST(PowerSaveFollower, PresentAbsentPresentAsksEachSleepOnce)
{
    FollowerRig rig;
    rig.follower.follow(SupplyKind::External);
    rig.follower.follow(SupplyKind::Battery);
    rig.follower.follow(SupplyKind::Battery);
    rig.follower.follow(SupplyKind::External);
    EXPECT_EQ(rig.station.asked,
              (Asked{StationPowerSave::None, StationPowerSave::MinModem,
                     StationPowerSave::None}));
}
