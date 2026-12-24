// uses-cert: stamp-file GOLD E886-993F-A892-C4F2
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
using power::ShipOutcome;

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

/// Bus over the recording charger that attaches VBUS right after the
/// first write of REG09, as an adapter plugged in during the delay write.
// uses-cert: stamp GOLD 22B8-9045-7E0C-F5BF
class PluggingBus final : public platform::II2cBus {
public:
    /// Forwards to the charger, which must outlive this.
    // uses-cert: stamp GOLD 575B-16F8-DB97-EA98
    explicit PluggingBus(power_test::RecordingI2cBus& inner) noexcept
        : inner_{inner}
    {
    }

    // uses-cert: stamp GOLD A9A5-CD64-11D2-5E7F
    platform::PlatformStatus probe(core::I2cAddress address,
                                   platform::I2cTimeout timeout) override
    {
        return inner_.probe(address, timeout);
    }

    // uses-cert: stamp GOLD A935-4184-AF43-263B
    platform::PlatformStatus write(core::I2cAddress address,
                                   std::span<const std::uint8_t> data,
                                   platform::I2cTimeout timeout) override
    {
        const auto status = inner_.write(address, data, timeout);
        if (power::ChargerRegister{data.front()} ==
            power::kRegMiscOperation) {
            inner_.setByte(power::kRegInputAdc,
                           power::kVbusGoodBit.value());
        }
        return status;
    }

    // The driver reads the charger only with writeRead.
    // uses-cert: stamp GOLD 8AE3-E5C1-42E0-C706
    platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress, std::span<std::uint8_t>,
        platform::I2cTimeout) override
    {
        return std::unexpected(platform::PlatformError::Driver);
    }

    // uses-cert: stamp GOLD 13CF-BFF2-64E7-470B
    platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override
    {
        return inner_.writeRead(exchange);
    }

private:
    power_test::RecordingI2cBus& inner_;
};

}  // namespace

// uses-cert: stamp GOLD B612-E6A8-E7B9-7F30
TEST(Bq25896Ship, ADelayedShipWritesTheDelayFirstAndKeepsTheOtherBits)
{
    ShipRig rig;
    ASSERT_EQ(rig.charger.ship().enter(ShipDelay::Delayed).value(),
              ShipOutcome::Armed);
    EXPECT_EQ(rig.misc(), power_test::kMiscDelayedShipByte);
    const auto writes = rig.miscWrites();
    ASSERT_EQ(writes.size(), 2U);
    EXPECT_EQ(writes.front() & power::kBatfetOffBit.value(), 0);
    EXPECT_NE(writes.front() & power::kBatfetDelayBit.value(), 0);
}

// uses-cert: stamp GOLD A6F4-B413-257E-7DC6
TEST(Bq25896Ship, AnImmediateShipClearsTheDelay)
{
    ShipRig rig;
    rig.bus.setByte(power::kRegMiscOperation,
                    power_test::kMiscDelayKeptByte);
    ASSERT_EQ(rig.charger.ship().enter(ShipDelay::Immediate).value(),
              ShipOutcome::Armed);
    EXPECT_EQ(rig.misc(), power_test::kMiscImmediateShipByte);
}

// uses-cert: stamp GOLD 0641-98A3-64B7-828B
TEST(Bq25896Ship, LeavingClearsTheShipBitOnly)
{
    ShipRig rig;
    ASSERT_EQ(rig.charger.ship().enter(ShipDelay::Delayed).value(),
              ShipOutcome::Armed);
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

// uses-cert: stamp GOLD FF0C-78C5-ACC9-71BF
TEST(Bq25896Ship, AnAdapterInBeforeStopsBeforeAnyWrite)
{
    ShipRig rig;
    rig.bus.setByte(power::kRegInputAdc, power::kVbusGoodBit.value());
    EXPECT_EQ(rig.charger.ship().enter(ShipDelay::Delayed).value(),
              ShipOutcome::InputPresent);
    EXPECT_TRUE(rig.miscWrites().empty());
    rig.bus.inject({.refusedRead = power::kRegInputAdc});
    EXPECT_EQ(rig.charger.ship().enter(ShipDelay::Delayed).value(),
              ShipOutcome::InputUnread);
    EXPECT_TRUE(rig.miscWrites().empty());
}

// uses-cert: stamp GOLD D29E-5DAE-81DE-A04A
TEST(Bq25896Ship, AnAdapterInDuringTheDelayWriteNeverOpensTheBatfet)
{
    ShipRig rig;
    PluggingBus plugging{rig.bus};
    power::Bq25896 charger{plugging};
    EXPECT_EQ(charger.ship().enter(ShipDelay::Delayed).value(),
              ShipOutcome::InputPresent);
    EXPECT_EQ(rig.miscWrites().size(), 1U);
    EXPECT_EQ(rig.misc() & power::kBatfetOffBit.value(), 0);
}

// uses-cert: stamp GOLD B40F-81D3-A2E2-7E02
TEST(Bq25896Ship, ReconnectClearsAnArmedShipModeOnly)
{
    ShipRig rig;
    ASSERT_TRUE(rig.charger.ship().reconnect().has_value());
    EXPECT_TRUE(rig.miscWrites().empty());
    rig.bus.setByte(power::kRegMiscOperation,
                    power_test::kMiscDelayedShipByte);
    ASSERT_TRUE(rig.charger.ship().reconnect().has_value());
    EXPECT_EQ(rig.misc(), power_test::kMiscDelayKeptByte);
}
