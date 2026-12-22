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
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// An empty EEPROM and the time of its driver.
struct FakeChips {
    /// The EEPROM and its bus.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler of the driver.
    storage_test::FakeTime time;
};

/// The probe over a programmed EEPROM.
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
    Rig()
    {
        std::ranges::copy(storage_test::kEui,
                          chips.bus.memory().begin() +
                              storage::kEepromEuiAddress);
    }

    /// Calls on the I2C bus.
    [[nodiscard]] std::size_t traffic() const { return chips.bus.calls(); }
};

}  // namespace

TEST(IdentityProbe, TouchesNoChipBeforeATick)
{
    const Rig rig;
    EXPECT_EQ(rig.traffic(), 0U);
}

TEST(IdentityProbe, ReadsTheIdentifierAtTheFirstTick)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    expectReading(rig.eui, Outcome::Passed, "ok");
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kFirstReadMs);
}

TEST(IdentityProbe, DoesNotReadAgainBeforeAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeRefresh));
    EXPECT_EQ(rig.traffic(), after);
}

TEST(IdentityProbe, ReadsAgainAfterAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kAtRefresh));
    EXPECT_GT(rig.traffic(), after);
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kAtRefreshMs);
}

TEST(IdentityProbe, CountsTheNextMinuteFromTheLastRead)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.probe.tick(at(diag_test::kAtRefresh));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeThird));
    EXPECT_EQ(rig.traffic(), after);
}

TEST(IdentityProbe, ReportsAChipThatStoppedAnswering)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.chips.bus.faults().reading = platform::PlatformError::Nack;
    rig.probe.tick(at(diag_test::kAtRefresh));
    expectReading(rig.eui, Outcome::Failed, "nack");
}
