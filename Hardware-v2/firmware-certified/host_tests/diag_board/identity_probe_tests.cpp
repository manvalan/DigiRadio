// uses-cert: stamp-file GOLD 9F10-20E5-7158-7B48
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
// uses-cert: stamp GOLD 960B-E325-1733-6D8C
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// An empty EEPROM and the time of its driver.
// uses-cert: stamp GOLD AAEE-DE7D-012B-64D9
struct FakeChips {
    /// The EEPROM and its bus.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler of the driver.
    storage_test::FakeTime time;
};

/// The probe over a programmed EEPROM.
// uses-cert: stamp GOLD C915-E0E4-CF22-C7F3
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
    // uses-cert: stamp GOLD AD22-9F96-82E9-8124
    Rig()
    {
        std::ranges::copy(storage_test::kEui,
                          chips.bus.memory().begin() +
                              storage::kEepromEuiAddress);
    }

    /// Calls on the I2C bus.
    // uses-cert: stamp GOLD E91F-DDAD-5ADF-5A6F
    [[nodiscard]] std::size_t traffic() const { return chips.bus.calls(); }
};

}  // namespace

// uses-cert: stamp GOLD 2DD7-6007-A413-2AB9
TEST(IdentityProbe, TouchesNoChipBeforeATick)
{
    const Rig rig;
    EXPECT_EQ(rig.traffic(), 0U);
}

// uses-cert: stamp GOLD 3408-970E-A239-E694
TEST(IdentityProbe, ReadsTheIdentifierAtTheFirstTick)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    expectReading(rig.eui, Outcome::Passed, "ok");
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD F09F-CFC5-0CD4-4703
TEST(IdentityProbe, DoesNotReadAgainBeforeAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeRefresh));
    EXPECT_EQ(rig.traffic(), after);
}

// uses-cert: stamp GOLD 0292-F906-6FB7-358D
TEST(IdentityProbe, ReadsAgainAfterAMinute)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kAtRefresh));
    EXPECT_GT(rig.traffic(), after);
    EXPECT_EQ(rig.eui.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD C95B-6A84-ABC2-9CFD
TEST(IdentityProbe, CountsTheNextMinuteFromTheLastRead)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.probe.tick(at(diag_test::kAtRefresh));
    const std::size_t after = rig.traffic();
    rig.probe.tick(at(diag_test::kBeforeThird));
    EXPECT_EQ(rig.traffic(), after);
}

// uses-cert: stamp GOLD DD3D-D965-68C4-0CCE
TEST(IdentityProbe, ReportsAChipThatStoppedAnswering)
{
    Rig rig;
    rig.probe.tick(at(diag_test::kFirstReadAt));
    rig.chips.bus.faults().reading = platform::PlatformError::Nack;
    rig.probe.tick(at(diag_test::kAtRefresh));
    expectReading(rig.eui, Outcome::Failed, "nack");
}
