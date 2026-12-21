// uses-cert: stamp-file GOLD 7D1C-8AE4-0C7A-33A5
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
#include "platform/i2c_bus.hpp"

namespace {

using platform::I2cExchange;
using platform::I2cTiming;
using platform::PlatformError;
using platform_test::FakeI2cBus;

/// Timing that every transfer in these tests passes to the bus.
constexpr I2cTiming kTiming{platform_test::kTestTimeoutMs};

}  // namespace

// uses-cert: stamp GOLD 2326-668B-6135-C0BB
TEST(I2cBus, DefaultTimeoutIsFiftyMilliseconds)
{
    EXPECT_EQ(platform::kI2cDefaultTimeoutMs,
              platform_test::kExpectedDefaultTimeoutMs);
}

// uses-cert: stamp GOLD BC3A-407B-1E63-43BA
TEST(I2cBus, ProbeOfPresentDeviceIsAcknowledged)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    EXPECT_TRUE(
        bus.probe(platform_test::kPresentAddress, kTiming).has_value());
}

// uses-cert: stamp GOLD 1579-216B-4F2D-BF29
TEST(I2cBus, ProbeOfAbsentDeviceIsNacked)
{
    FakeI2cBus bus;
    const auto status = bus.probe(platform_test::kAbsentAddress, kTiming);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD 3F14-8BF9-3F6F-C491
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
        platform_test::kPresentAddress, request, reply, kTiming});
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform_test::kValueLength);
    EXPECT_EQ(reply, value);
}

// uses-cert: stamp GOLD F37A-55C8-EE4C-42F4
TEST(I2cBus, WrittenValueReadsBackThroughWriteRead)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> payload{
        platform_test::kRegisterSecond, platform_test::kValueFirst,
        platform_test::kValueSecond, platform_test::kValueThird};
    ASSERT_TRUE(
        bus.write(platform_test::kPresentAddress, payload, kTiming)
            .has_value());
    const std::vector<std::uint8_t> request{platform_test::kRegisterSecond};
    std::vector<std::uint8_t> reply(platform_test::kValueLength);
    const auto count = bus.writeRead(I2cExchange{
        platform_test::kPresentAddress, request, reply, kTiming});
    ASSERT_TRUE(count.has_value());
    const std::vector<std::uint8_t> expected{platform_test::kValueFirst,
                                             platform_test::kValueSecond,
                                             platform_test::kValueThird};
    EXPECT_EQ(reply, expected);
}

// uses-cert: stamp GOLD C9C5-C97F-9BFC-A820
TEST(I2cBus, ReadOfAbsentDeviceIsNackedWithoutByteCount)
{
    FakeI2cBus bus;
    std::vector<std::uint8_t> buffer(platform_test::kValueLength);
    const auto result =
        bus.read(platform_test::kAbsentAddress, buffer, kTiming);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD EA3F-0D19-B86E-C0BF
TEST(I2cBus, ForcedErrorPropagatesOnlyOnce)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    bus.failNext(PlatformError::Timeout);
    const auto first =
        bus.probe(platform_test::kPresentAddress, kTiming);
    ASSERT_FALSE(first.has_value());
    EXPECT_EQ(first.error(), PlatformError::Timeout);
    EXPECT_TRUE(bus.probe(platform_test::kPresentAddress, kTiming)
                    .has_value());
    EXPECT_EQ(bus.errorCount(), 1U);
}

// uses-cert: stamp GOLD 5F1C-CD8E-128D-CD5A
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
        platform_test::kPresentAddress, request, reply, kTiming});
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform_test::kShortBufferLength);
    const std::vector<std::uint8_t> expected{platform_test::kValueFirst,
                                             platform_test::kValueSecond};
    EXPECT_EQ(reply, expected);
}

// uses-cert: stamp GOLD 1B97-58AE-6AD6-2015
TEST(I2cBus, CallLogRecordsEachTransferInOrder)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    const std::vector<std::uint8_t> payload{platform_test::kRegisterFirst};
    (void)bus.probe(platform_test::kPresentAddress, kTiming);
    (void)bus.write(platform_test::kPresentAddress, payload, kTiming);
    const std::vector<std::string> expected{
        platform_test::kCallProbe, platform_test::kCallWrite};
    EXPECT_EQ(bus.calls(), expected);
}
