// uses-cert: stamp-file GOLD EB15-38F9-D20B-B941
/// @file
/// Host tests of a round of the USB task: the cable of the power task,
/// the health card, and the download asked.

#include <gtest/gtest.h>

#include <optional>
#include <string>

#include "power/power_status_cell.hpp"
#include "usb/deferred_download.hpp"
#include "usb/usb_upkeep.hpp"
#include "usb_fakes.hpp"

using usb::CableState;
using usb_test::Journal;

namespace {

/// The chip of the tests: v0.1.
constexpr usb::ChipRevision kChip{0, 1};

/// The fakes that write the journal.
// uses-cert: stamp GOLD E145-4A6D-CDC7-A0ED
struct Ends {
    Journal journal;
    usb_test::FakeLink link{journal};
    usb_test::FakeDelay delay{journal};
    usb_test::FakeRom exit{journal};
};

/// The serial port and what it works with.
// uses-cert: stamp GOLD 0EF6-E13F-D7F7-DD38
struct Port {
    usb_test::OpenGate gate;
    usb::DeferredDownload asked;
    usb_test::SerialLines out;
    usb::SerialSession serial{{gate, asked, out, {}}};
};

/// The upkeep over fakes.
// uses-cert: stamp GOLD D941-098F-1F98-8A06
struct Rig {
    Ends ends;
    power::PowerStatusCell power;
    usb::LinkKeeper keeper{ends.link, ends.delay};
    Port port;
    usb::UsbHealth health;
    usb::UsbUpkeep upkeep{{power, keeper, port.serial, health, kChip},
                          {port.asked, ends.exit}};

    /// A power round with this VBUS, or none read.
    // uses-cert: stamp GOLD 7E3E-1373-877F-1907
    void round(std::optional<power::VbusPresence> vbus)
    {
        power::PowerStatus status;
        status.reading.emplace();
        status.reading->vbus = vbus;
        power.onRound(status, {});
    }

    /// One round of the USB task.
    // uses-cert: stamp GOLD 1599-CF86-3D9A-B5FF
    void tick()
    {
        upkeep.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    /// The health card as it reads now.
    // uses-cert: stamp GOLD EA22-D0FF-628B-CF78
    std::string card() const
    {
        const auto value = health.renderValue();
        return value.has_value() ? std::string{value->text()} : "";
    }
};

}  // namespace

/// Before the first power round nothing moves, and the card says so.
// uses-cert: stamp GOLD 0DDE-3888-62E2-AFFE
TEST(UsbUpkeep, WaitsForTheFirstPowerRound)
{
    Rig rig;
    rig.tick();
    EXPECT_TRUE(rig.ends.journal.empty());
    EXPECT_EQ(rig.card(), R"({"cable":"unknown","link":"off","speed":null,)"
                          R"("chip":"v0.1","download":"none"})");
}

/// VBUS present: install; the card shows the link.
// uses-cert: stamp GOLD 0C33-C55A-0054-E8CC
TEST(UsbUpkeep, CableInstalls)
{
    Rig rig;
    rig.round(power::VbusPresence::Present);
    rig.tick();
    EXPECT_EQ(rig.ends.journal, (Journal{"install"}));
    EXPECT_EQ(rig.card(),
              R"({"cable":"present","link":"connected","speed":null,)"
              R"("chip":"v0.1","download":"none"})");
}

/// VBUS not read (no charger): install too.
// uses-cert: stamp GOLD 89C5-A1D3-31D0-BEB9
TEST(UsbUpkeep, UnreadVbusInstalls)
{
    Rig rig;
    rig.round(std::nullopt);
    rig.tick();
    EXPECT_EQ(rig.ends.journal, (Journal{"install"}));
}

/// Mounted: the card shows the speed the host negotiated.
// uses-cert: stamp GOLD C8E7-0C31-E5EF-0649
TEST(UsbUpkeep, CardShowsTheNegotiatedSpeed)
{
    Rig rig;
    rig.round(power::VbusPresence::Present);
    rig.tick();
    rig.ends.link.isMounted = true;
    rig.tick();
    EXPECT_EQ(rig.card(),
              R"({"cable":"present","link":"mounted","speed":"high",)"
              R"("chip":"v0.1","download":"none"})");
}

/// VBUS gone: disconnect.
// uses-cert: stamp GOLD E21F-36C7-C055-838F
TEST(UsbUpkeep, CableOutDisconnects)
{
    Rig rig;
    rig.round(power::VbusPresence::Present);
    rig.tick();
    rig.round(power::VbusPresence::Absent);
    rig.tick();
    EXPECT_EQ(rig.ends.journal, (Journal{"install", "disconnect"}));
}

/// A download asked is made at the next round, before anything else.
// uses-cert: stamp GOLD 6088-796F-B0EC-E5C2
TEST(UsbUpkeep, MakesTheDownloadAsked)
{
    Rig rig;
    rig.round(power::VbusPresence::Present);
    rig.port.serial.receive("download\n");
    rig.tick();
    EXPECT_EQ(rig.ends.journal, (Journal{"rom"}));
}

/// The card shows the last request of the download.
// uses-cert: stamp GOLD B5BD-B201-A93E-16ED
TEST(UsbUpkeep, CardShowsTheLastRequest)
{
    Rig rig;
    rig.port.gate.open = false;
    rig.round(power::VbusPresence::Absent);
    rig.port.serial.receive("download\n");
    rig.tick();
    EXPECT_EQ(rig.card(), R"({"cable":"absent","link":"off","speed":null,)"
                          R"("chip":"v0.1","download":"busy"})");
}
