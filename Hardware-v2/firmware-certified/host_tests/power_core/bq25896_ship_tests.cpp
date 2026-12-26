// uses-cert: stamp-file GOLD 5617-3F97-1EC6-6118
/// @file
/// Host tests of the shutdown bits of the BQ25896 on a recording bus.

#include <gtest/gtest.h>

#include <algorithm>

#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power/bq25896_ship.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using power::ShipDelay;

/// A charger identified by its start-up, with the shutdown over it.
// uses-cert: stamp GOLD BB72-3BDF-E6F5-E204
struct ShipBusRig {
    // uses-cert: stamp GOLD D2F4-A454-9439-8294
    ShipBusRig()
    {
        static_cast<void>(charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge)));
        startWrites = bus.writes().size();
    }

    /// The writes sent after the start-up.
    // uses-cert: stamp GOLD 5F05-01A1-C8E8-2920
    [[nodiscard]] std::vector<power_test::RegisterWrite> shipWrites() const
    {
        const auto& all = bus.writes();
        return {all.begin() + static_cast<long>(startWrites), all.end()};
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power::Bq25896Ship ship{charger};
    std::size_t startWrites{0};
};

// uses-cert: stamp GOLD 2CC6-C2F2-8F63-D84B
TEST(Bq25896Ship, TouchesOnlyReg09Bits3And5)
{
    ShipBusRig rig;
    rig.bus.setByte(power::kRegBatfet, power_test::kReg09OtherBits);
    ASSERT_TRUE(rig.ship.armDelay(ShipDelay::Delayed));
    ASSERT_TRUE(rig.ship.disableBatfet());
    ASSERT_TRUE(rig.ship.enableBatfet());
    ASSERT_TRUE(rig.ship.armDelay(ShipDelay::Immediate));
    const auto writes = rig.shipWrites();
    ASSERT_FALSE(writes.empty());
    for (const auto& write : writes) {
        EXPECT_EQ(write.reg, power::kRegBatfet);
        EXPECT_EQ(write.value & ~power::kShipBitsMask.value(),
                  power_test::kReg09OtherBits);
    }
    EXPECT_EQ(rig.bus.byteAt(power::kRegBatfet),
              power_test::kReg09OtherBits);
}

// uses-cert: stamp GOLD 6FFB-8EE2-27C8-2349
TEST(Bq25896Ship, SetsTheDelayThenTheCut)
{
    ShipBusRig rig;
    rig.bus.setByte(power::kRegBatfet, 0);
    ASSERT_TRUE(rig.ship.armDelay(ShipDelay::Delayed));
    ASSERT_TRUE(rig.ship.disableBatfet());
    const auto bits = rig.ship.readShipBits();
    ASSERT_TRUE(bits.has_value());
    EXPECT_EQ(bits->value(), power::kShipBitsMask.value());
}

// uses-cert: stamp GOLD B591-431E-99BC-F178
TEST(Bq25896Ship, AWriteThatDoesNotStickIsAnError)
{
    ShipBusRig rig;
    rig.bus.inject({.stuckWrite = power::kRegBatfet});
    const auto cut = rig.ship.disableBatfet();
    ASSERT_FALSE(cut.has_value());
    EXPECT_EQ(cut.error(), platform::PlatformError::Driver);
}

// uses-cert: stamp GOLD 466C-17E4-DDE7-04E4
TEST(Bq25896Ship, ReadsOnlyTheShutdownBits)
{
    ShipBusRig rig;
    rig.bus.setByte(power::kRegBatfet, power_test::kReg09AllBits);
    const auto bits = rig.ship.readShipBits();
    ASSERT_TRUE(bits.has_value());
    EXPECT_EQ(bits->value(), power::kShipBitsMask.value());
}

// uses-cert: stamp GOLD 2827-3057-BD7B-FBEE
TEST(Bq25896Ship, AnUnidentifiedChargerIsNeverWritten)
{
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power::Bq25896Ship ship{charger};
    EXPECT_FALSE(ship.disableBatfet().has_value());
    EXPECT_FALSE(ship.armDelay(ShipDelay::Delayed).has_value());
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD 3A37-696B-F201-6020
TEST(Bq25896Ship, ReadsVbusFromReg11)
{
    ShipBusRig rig;
    rig.bus.setByte(power::kRegInputAdc, power::kVbusGoodBit.value());
    EXPECT_EQ(rig.ship.readInput(), power::VbusPresence::Present);
    rig.bus.setByte(power::kRegInputAdc, 0);
    EXPECT_EQ(rig.ship.readInput(), power::VbusPresence::Absent);
}

}  // namespace
