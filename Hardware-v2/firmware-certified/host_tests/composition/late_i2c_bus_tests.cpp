// uses-cert: stamp-file GOLD FBFB-E0F5-F7D7-578C
/// @file
/// Host tests of the I2C bus that the start attaches late.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "composition/late_i2c_bus.hpp"
#include "fake_eeprom_bus.hpp"
#include "platform/board_constants.hpp"

namespace {

/// Any time limit: the fakes do not wait.
constexpr platform::I2cTiming kTiming{.timeoutMs = 1};

}  // namespace

// uses-cert: stamp GOLD 45E1-41D3-6931-F3E9
TEST(LateI2cBus, FailsWithDriverBeforeAttach)
{
    composition::LateI2cBus bus;
    const auto status = bus.probe(platform::kAddrEeprom, kTiming);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), platform::PlatformError::Driver);
}

// uses-cert: stamp GOLD 7FA1-E0EE-1D30-E773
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
        .timing = kTiming}));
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
