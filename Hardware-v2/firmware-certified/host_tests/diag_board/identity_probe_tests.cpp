// uses-cert: stamp-file GOLD FA48-64D5-F5D3-A909
/// @file
/// Host tests of the periodic read of the identifier, over the real driver
/// of a fake EEPROM.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "diag_board/identity_probe.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_eeprom_bus.hpp"
#include "fake_spi_nor.hpp"
#include "storage_test_constants.hpp"

namespace {

using diag::Outcome;
using diag_test::expectReading;

/// An instant of the clock.
// uses-cert: stamp GOLD 6D74-1C9D-EA6F-F4E6
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// An empty EEPROM and the time of its driver.
// uses-cert: stamp GOLD 25C6-46B5-4EFA-A475
struct FakeChips {
    /// The EEPROM and its bus.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler of the driver.
    storage_test::FakeTime time;
};

/// The probe over a programmed EEPROM.
// uses-cert: stamp GOLD 87C7-94C7-DA99-9505
struct Rig {
    /// What the driver talks to.
    FakeChips chips;
    /// The real EEPROM driver.
    storage::Eeprom24 eeprom{{chips.bus, chips.time, chips.time}};
    /// Check of the identifier.
    diag::Eui64Check eui;
    /// Probe under test.
    diag::IdentityProbe probe{{eeprom, eui}};

    /// Programs the EEPROM with an identifier.
    // uses-cert: stamp GOLD 6E49-58F2-9227-02FC
    Rig()
    {
        std::ranges::copy(storage_test::kEui,
                          chips.bus.memory().begin() +
                              storage::kEepromEuiAddress);
    }

    /// Calls on the I2C bus.
    // uses-cert: stamp GOLD CD0F-4DA3-895E-EE8A
    [[nodiscard]] std::size_t traffic() const { return chips.bus.calls(); }
};

}  // namespace

// uses-cert: stamp GOLD A79C-D85A-3EA5-B7E6
TEST(IdentityProbe, TouchesNoChipBeforeATick)
{
    const Rig rig;
    EXPECT_EQ(rig.traffic(), 0U);
}

// uses-cert: stamp GOLD 8375-2C35-646B-C01C
TEST(IdentityProbe, ReadsTheIdentifierAtTheFirstTick)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    expectReading(rig.eui, Outcome::Passed, "ok");
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD 6365-D997-E54A-A812
TEST(IdentityProbe, DoesNotReadAgainBeforeAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeRefresh));
    EXPECT_EQ(rig.traffic(), after);
}

// uses-cert: stamp GOLD B656-907F-735C-92C3
TEST(IdentityProbe, ReadsAgainAfterAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kAtRefresh));
    EXPECT_GT(rig.traffic(), after);
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD EB67-760A-3563-A990
TEST(IdentityProbe, CountsTheNextMinuteFromTheLastRead)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.probe.tick(at(diag_test::kAtRefresh));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeThird));
    EXPECT_EQ(rig.traffic(), after);
}

// uses-cert: stamp GOLD 2FD6-E8E0-10E7-B057
TEST(IdentityProbe, ReportsAChipThatStoppedAnswering)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.chips.bus.faults().reading = platform::PlatformError::Nack;
    rig.probe.tick(at(diag_test::kAtRefresh));
    expectReading(rig.eui, Outcome::Failed, "nack");
}
