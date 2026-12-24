// uses-cert: stamp-file GOLD A88A-9F20-8134-BC45
/// @file
/// Host tests of the I2C bus interface, run through its fake.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "fake_i2c_bus.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/i2c_bus.hpp"

namespace {

using platform::I2cExchange;
using platform::I2cTimeout;
using platform::PlatformError;
using platform_test::FakeI2cBus;

/// Timeout that every transfer in these tests passes to the bus.
constexpr I2cTimeout kTimeout = I2cTimeout::fixed(
    core::Delay<core::ms>{platform_test::kTestTimeoutMs});

}  // namespace

// uses-cert: stamp GOLD 1A09-6866-EE5C-C099
TEST(I2cBus, DefaultTimeoutIsFiftyMilliseconds)
{
    EXPECT_EQ(platform::kI2cDefaultTimeout.value().value(),
              platform_test::kExpectedDefaultTimeoutMs);
}

// uses-cert: stamp GOLD 8B11-20CC-1DA1-5DB2
TEST(I2cBus, ProbeOfPresentDeviceIsAcknowledged)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    EXPECT_TRUE(
        bus.probe(platform_test::kPresentAddress, kTimeout).has_value());
}

// uses-cert: stamp GOLD 5EA0-B97F-1627-098B
TEST(I2cBus, ProbeOfAbsentDeviceIsNacked)
{
    FakeI2cBus bus;
    const auto status = bus.probe(platform_test::kAbsentAddress, kTimeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD F994-CD1B-503C-0D64
TEST(I2cBus, WriteReadReturnsRegistersSetByTheTest)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> value{platform_test::kValueFirst,
                                          platform_test::kValueSecond,
                                          platform_test::kValueThird};
    bus.setRegister(platform_test::kPresentAddress,
                    platform_test::kRegisterFirst, value);
    const std::vector<std::uint8_t> request{platform_test::kRegisterFirst};
    std::vector<std::uint8_t> reply(platform_test::kValueLength);
    const auto count = bus.writeRead(I2cExchange{
        platform_test::kPresentAddress, request, reply, kTimeout});
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform::byteCount(platform_test::kValueLength));
    EXPECT_EQ(reply, value);
}

// uses-cert: stamp GOLD 06B2-97E7-4494-109D
TEST(I2cBus, WrittenValueReadsBackThroughWriteRead)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> payload{
        platform_test::kRegisterSecond, platform_test::kValueFirst,
        platform_test::kValueSecond, platform_test::kValueThird};
    ASSERT_TRUE(
        bus.write(platform_test::kPresentAddress, payload, kTimeout)
            .has_value());
    const std::vector<std::uint8_t> request{platform_test::kRegisterSecond};
    std::vector<std::uint8_t> reply(platform_test::kValueLength);
    const auto count = bus.writeRead(I2cExchange{
        platform_test::kPresentAddress, request, reply, kTimeout});
    ASSERT_TRUE(count.has_value());
    const std::vector<std::uint8_t> expected{platform_test::kValueFirst,
                                             platform_test::kValueSecond,
                                             platform_test::kValueThird};
    EXPECT_EQ(reply, expected);
}

// uses-cert: stamp GOLD 5893-6424-871C-E93C
TEST(I2cBus, ReadOfAbsentDeviceIsNackedWithoutByteCount)
{
    FakeI2cBus bus;
    std::vector<std::uint8_t> buffer(platform_test::kValueLength);
    const auto result =
        bus.read(platform_test::kAbsentAddress, buffer, kTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD EAD4-FB39-78CB-94D3
TEST(I2cBus, ForcedErrorPropagatesOnlyOnce)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    bus.failNext(PlatformError::Timeout);
    const auto first =
        bus.probe(platform_test::kPresentAddress, kTimeout);
    ASSERT_FALSE(first.has_value());
    EXPECT_EQ(first.error(), PlatformError::Timeout);
    EXPECT_TRUE(bus.probe(platform_test::kPresentAddress, kTimeout)
                    .has_value());
    EXPECT_EQ(bus.errorCount(), 1U);
}

// uses-cert: stamp GOLD 1B33-8413-3EE7-96BE
TEST(I2cBus, ReplyBufferSmallerThanRegisterReturnsOnlyBufferSize)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> value{platform_test::kValueFirst,
                                          platform_test::kValueSecond,
                                          platform_test::kValueThird};
    bus.setRegister(platform_test::kPresentAddress,
                    platform_test::kRegisterFirst, value);
    const std::vector<std::uint8_t> request{platform_test::kRegisterFirst};
    std::vector<std::uint8_t> reply(platform_test::kShortBufferLength);
    const auto count = bus.writeRead(I2cExchange{
        platform_test::kPresentAddress, request, reply, kTimeout});
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform::byteCount(platform_test::kShortBufferLength));
    const std::vector<std::uint8_t> expected{platform_test::kValueFirst,
                                             platform_test::kValueSecond};
    EXPECT_EQ(reply, expected);
}

// uses-cert: stamp GOLD D2C7-9D37-97D8-747C
TEST(I2cBus, CallLogRecordsEachTransferInOrder)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> payload{platform_test::kRegisterFirst};
    (void)bus.probe(platform_test::kPresentAddress, kTimeout);
    (void)bus.write(platform_test::kPresentAddress, payload, kTimeout);
    const std::vector<std::string> expected{
        platform_test::kCallProbe, platform_test::kCallWrite};
    EXPECT_EQ(bus.calls(), expected);
}
