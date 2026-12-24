// uses-cert: stamp-file GOLD 3AE9-8019-BE36-7C46
/// @file
/// Host tests of the ship mode of the BQ25896.

#include <gtest/gtest.h>

#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"
#include "shutdown_test_constants.hpp"

namespace {

using platform::PlatformError;
using power::ShipDelay;

/// A charger with REG09 at its reset value.
// uses-cert: stamp GOLD 26F5-BFB6-5A45-0137
struct ShipRig {
    // uses-cert: stamp GOLD 92C0-77A9-8007-CB70
    ShipRig() { bus.setByte(power::kRegMiscOperation, kReset); }

    // uses-cert: stamp GOLD D75C-CC0B-6D1D-61FB
    [[nodiscard]] std::uint8_t misc() { return bus.byteAt(kMisc); }

    /// Writes to REG09, oldest first.
    // uses-cert: stamp GOLD FF66-F27C-AF79-75F5
    [[nodiscard]] std::vector<std::uint8_t> miscWrites() const
    {
        std::vector<std::uint8_t> bytes;
        for (const auto& write : bus.writes()) {
            if (write.reg == kMisc) {
                bytes.push_back(write.value);
            }
        }
        return bytes;
    }

    static constexpr power::ChargerRegister kMisc = power::kRegMiscOperation;
    static constexpr std::uint8_t kReset = power_test::kMiscResetByte;
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
};

}  // namespace

// uses-cert: stamp GOLD C406-B53C-892A-7DC7
TEST(Bq25896Ship, ADelayedShipWritesTheDelayFirstAndKeepsTheOtherBits)
{
    ShipRig rig;
    ASSERT_TRUE(rig.charger.ship().enter(ShipDelay::Delayed).has_value());
    EXPECT_EQ(rig.misc(), power_test::kMiscDelayedShipByte);
    const auto writes = rig.miscWrites();
    ASSERT_EQ(writes.size(), 2U);
    EXPECT_EQ(writes.front() & power::kBatfetOffBit.value(), 0);
    EXPECT_NE(writes.front() & power::kBatfetDelayBit.value(), 0);
}

// uses-cert: stamp GOLD 68F6-9504-1EDE-4169
TEST(Bq25896Ship, AnImmediateShipClearsTheDelay)
{
    ShipRig rig;
    rig.bus.setByte(power::kRegMiscOperation,
                    power_test::kMiscDelayKeptByte);
    ASSERT_TRUE(rig.charger.ship().enter(ShipDelay::Immediate).has_value());
    EXPECT_EQ(rig.misc(), power_test::kMiscImmediateShipByte);
}

// uses-cert: stamp GOLD E152-1CA4-9AEF-5786
TEST(Bq25896Ship, LeavingClearsTheShipBitOnly)
{
    ShipRig rig;
    ASSERT_TRUE(rig.charger.ship().enter(ShipDelay::Delayed).has_value());
    ASSERT_TRUE(rig.charger.ship().leave().has_value());
    EXPECT_EQ(rig.misc(), power_test::kMiscDelayKeptByte);
}

// uses-cert: stamp GOLD DA80-C7A5-8E5C-5012
TEST(Bq25896Ship, ADelayThatDoesNotHoldNeverOpensTheBatfet)
{
    ShipRig rig;
    rig.bus.inject({.stuckWrite = power::kRegMiscOperation});
    const auto result = rig.charger.ship().enter(ShipDelay::Delayed);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_EQ(rig.miscWrites().size(), 1U);
}

// uses-cert: stamp GOLD 3DDB-A638-7873-A825
TEST(Bq25896Ship, AnotherPartIsNeverWritten)
{
    ShipRig rig;
    rig.bus.setByte(power::ChargerRegister{power_test::kExpectedPartRegister},
                    power_test::kLowPartByte);
    const auto result = rig.charger.ship().enter(ShipDelay::Delayed);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::WrongDevice);
    EXPECT_TRUE(rig.bus.writes().empty());
}
