// uses-cert: stamp-file GOLD 55D0-2BA3-D084-EC34
/// @file
/// Host tests of the periodic read of the identity, over the real drivers
/// of fake chips.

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

/// A good U3, an empty EEPROM and the time of their drivers.
// uses-cert: stamp GOLD 231F-EBAC-E181-C8E5
struct FakeChips {
    /// The flash on SPI3.
    storage_test::FakeSpiNor spi{storage_test::kGd25q128Answer,
                                 diag_test::kProbeFlashBytes};
    /// The EEPROM and its bus.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler of the drivers.
    storage_test::FakeTime time;
};

/// The probe over a good U3 and a programmed EEPROM.
// uses-cert: stamp GOLD 7B27-581E-D93C-E360
struct Rig {
    /// What the drivers talk to.
    FakeChips chips;
    /// The real flash driver.
    storage::SpiNorFlash u3{{chips.spi, chips.time, chips.time}};
    /// The real EEPROM driver.
    storage::Eeprom24 eeprom{{chips.bus, chips.time, chips.time}};
    /// Check of U3.
    diag::FlashU3Check flash;
    /// Check of the identifier.
    diag::Eui64Check eui;
    /// Probe under test.
    diag::IdentityProbe probe{{u3, eeprom, flash, eui}};

    /// Programs the EEPROM with an identifier.
    // uses-cert: stamp GOLD 6E49-58F2-9227-02FC
    Rig()
    {
        std::ranges::copy(storage_test::kEui,
                          chips.bus.memory().begin() +
                              storage::kEepromEuiAddress);
    }

    /// Exchanges on SPI3 plus calls on the I2C bus.
    // uses-cert: stamp GOLD 6809-A0E0-E5F5-327A
    [[nodiscard]] std::size_t traffic() const
    {
        return chips.spi.frames().size() + chips.bus.calls();
    }
};

}  // namespace

// uses-cert: stamp GOLD A79C-D85A-3EA5-B7E6
TEST(IdentityProbe, TouchesNoChipBeforeATick)
{
    const Rig rig;
    EXPECT_EQ(rig.traffic(), 0U);
}

// uses-cert: stamp GOLD EFD1-E5A4-3DDD-B1F8
TEST(IdentityProbe, ReadsBothAtTheFirstTick)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
    expectReading(rig.eui, Outcome::Passed, "ok");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kFirstReadMs);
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

// uses-cert: stamp GOLD 1161-F9CC-854C-3106
TEST(IdentityProbe, ReadsBothAgainAfterAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kAtRefresh));
    EXPECT_GT(rig.traffic(), after);
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtRefreshMs);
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

// uses-cert: stamp GOLD 6D85-8D73-64F1-A5F6
TEST(IdentityProbe, ReportsAChipThatStoppedAnswering)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.chips.spi.failOn(storage::kOpReadJedecId);
    rig.chips.bus.faults().reading = platform::PlatformError::Nack;
    rig.probe.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "spi_error");
    expectReading(rig.eui, Outcome::Failed, "nack");
}
