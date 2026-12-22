// uses-cert: stamp-file GOLD 5F64-4352-F699-21D2
/// @file
/// Host tests of the I2C bus that the start attaches late.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "composition/late_i2c_bus.hpp"
#include "fake_eeprom_bus.hpp"
#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"

namespace {

/// Any time limit: the fakes do not wait.
constexpr platform::I2cTimeout kTiming = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD 45E1-41D3-6931-F3E9
TEST(LateI2cBus, FailsWithDriverBeforeAttach)
{
    composition::LateI2cBus bus;
    const auto status = bus.probe(platform::kAddrEeprom, kTiming);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), platform::PlatformError::Driver);
}

// uses-cert: stamp GOLD 5181-5DE2-7F00-EEC4
TEST(LateI2cBus, EveryCallFailsBeforeAttach)
{
    composition::LateI2cBus bus;
    std::array<std::uint8_t, 1> buffer{};
    EXPECT_FALSE(bus.write(platform::kAddrEeprom, buffer, kTiming));
    EXPECT_FALSE(bus.read(platform::kAddrEeprom, buffer, kTiming));
    EXPECT_FALSE(bus.writeRead(platform::I2cExchange{
        .address = platform::kAddrEeprom,
        .request = buffer,
        .reply = buffer,
        .timeout = kTiming}));
}

// uses-cert: stamp GOLD 1DE4-23FD-6B88-4141
TEST(LateI2cBus, GoesToTheAttachedBus)
{
    storage_test::FakeEepromBus real;
    composition::LateI2cBus bus;
    bus.attach(real);
    EXPECT_TRUE(bus.probe(platform::kAddrEeprom, kTiming).has_value());
    EXPECT_EQ(real.calls(), 1U);
}
