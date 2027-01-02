// uses-cert: stamp-file GOLD 5D0D-F6D0-AEE9-842C
/// @file
/// Host tests of the step that follows VBUS with the sleep of the Wi-Fi
/// station (R2b in elementi/rete-lenta-scheda1.md).

#include <optional>

#include <gtest/gtest.h>

#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"
#include "composition/wifi_sleep_keeper.hpp"
#include "core/point.hpp"
#include "power/charger_measurements.hpp"
#include "power/power_status.hpp"
#include "power/power_status_cell.hpp"

#include "boot_core/fake_station_power_save.hpp"

namespace {

using boot::StationPowerSave;
using boot::SupplyKind;
using power::VbusPresence;
using power_save_test::Asked;
using power_save_test::FakeStation;

/// Any instant: the keeper does not look at the time.
constexpr core::Instant<core::ms> kAnyTime{core::Delay<core::ms>{0}};

/// A status whose charger answered with the given VBUS, or without it.
// uses-cert: stamp GOLD 2AAB-1BC3-D2FC-6312
power::PowerStatus statusWith(std::optional<VbusPresence> vbus)
{
    power::PowerStatus status{};
    status.reading = power::ChargerReading{.status = {}, .vbus = vbus};
    return status;
}

/// The cell, the station and the keeper over them.
// uses-cert: stamp GOLD 4A8C-586A-593C-F747
struct KeeperRig {
    /// Publishes a round of the charger with this VBUS, then ticks.
    // uses-cert: stamp GOLD 20CB-193D-F099-EC34
    void roundWith(std::optional<VbusPresence> vbus)
    {
        cell.onRound(statusWith(vbus), power::ChargeDecision{});
        keeper.tick(kAnyTime);
    }

    /// Where the power side publishes.
    power::PowerStatusCell cell;
    /// The station.
    FakeStation station;
    /// The step under test.
    composition::WifiSleepKeeper keeper{cell, station};
};

}  // namespace

/// VBUS present is an external supply, absent the battery.
// uses-cert: stamp GOLD 74CE-E547-FAA2-0BCD
TEST(WifiSleepSupply, VbusPresentIsExternalAndAbsentIsBattery)
{
    EXPECT_EQ(composition::supplyOf(statusWith(VbusPresence::Present)),
              SupplyKind::External);
    EXPECT_EQ(composition::supplyOf(statusWith(VbusPresence::Absent)),
              SupplyKind::Battery);
}

/// VBUS not read, or a charger that did not answer, gives no supply.
// uses-cert: stamp GOLD 72F6-0511-D088-AB85
TEST(WifiSleepSupply, AnUnreadVbusGivesNoSupply)
{
    EXPECT_EQ(composition::supplyOf(statusWith(std::nullopt)),
              std::nullopt);
    EXPECT_EQ(composition::supplyOf(power::PowerStatus{}), std::nullopt);
}

/// Before the first round of the charger the modem sleep is asked, once.
// uses-cert: stamp GOLD 08A6-C0EB-260F-4BF2
TEST(WifiSleepKeeper, BeforeTheFirstRoundTheModemSleepIsAskedOnce)
{
    KeeperRig rig;
    rig.keeper.tick(kAnyTime);
    rig.keeper.tick(kAnyTime);
    EXPECT_EQ(rig.station.asked, Asked{StationPowerSave::MinModem});
}

/// A board on its power supply asks the awake radio once, then nothing.
// uses-cert: stamp GOLD C92A-F9A2-2E5A-CADB
TEST(WifiSleepKeeper, VbusPresentAsksTheAwakeRadioOnce)
{
    KeeperRig rig;
    rig.roundWith(VbusPresence::Present);
    rig.roundWith(VbusPresence::Present);
    rig.roundWith(VbusPresence::Present);
    EXPECT_EQ(rig.station.asked, Asked{StationPowerSave::None});
}

/// A refused sleep is asked again at the next round.
// uses-cert: stamp GOLD 8802-4206-59FF-F94C
TEST(WifiSleepKeeper, ARefusalIsAskedAgainAtTheNextRound)
{
    KeeperRig rig;
    rig.station.refusing = true;
    rig.roundWith(VbusPresence::Present);
    rig.station.refusing = false;
    rig.roundWith(VbusPresence::Present);
    rig.roundWith(VbusPresence::Present);
    EXPECT_EQ(rig.station.asked,
              (Asked{StationPowerSave::None, StationPowerSave::None}));
}

/// Unplugged, then plugged again: modem sleep, then awake, each once.
// uses-cert: stamp GOLD E3FF-B457-FB30-D838
TEST(WifiSleepKeeper, PresentAbsentPresentFollowsVbus)
{
    KeeperRig rig;
    rig.roundWith(VbusPresence::Present);
    rig.roundWith(VbusPresence::Absent);
    rig.roundWith(VbusPresence::Absent);
    rig.roundWith(VbusPresence::Present);
    EXPECT_EQ(rig.station.asked,
              (Asked{StationPowerSave::None, StationPowerSave::MinModem,
                     StationPowerSave::None}));
}

/// VBUS that can no longer be read falls back to the modem sleep.
// uses-cert: stamp GOLD ECC7-8434-9147-C89E
TEST(WifiSleepKeeper, AVbusNoLongerReadFallsBackToTheModemSleep)
{
    KeeperRig rig;
    rig.roundWith(VbusPresence::Present);
    rig.roundWith(std::nullopt);
    EXPECT_EQ(rig.station.asked,
              (Asked{StationPowerSave::None, StationPowerSave::MinModem}));
}
