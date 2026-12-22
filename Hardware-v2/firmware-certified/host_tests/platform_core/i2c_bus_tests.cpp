// uses-cert: stamp-file GOLD BA64-FDCE-4F19-03D0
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

// uses-cert: stamp GOLD 05EB-0369-084A-6076
TEST(I2cBus, DefaultTimeoutIsFiftyMilliseconds)
{
    EXPECT_EQ(platform::kI2cDefaultTimeout.value().value(),
              platform_test::kExpectedDefaultTimeoutMs);
}

// uses-cert: stamp GOLD 7B5E-2033-E836-2FCD
TEST(I2cBus, ProbeOfPresentDeviceIsAcknowledged)
{
    FakeI2cBus bus;
    bus.addDevice(platform_test::kPresentAddress);
    EXPECT_TRUE(
        bus.probe(platform_test::kPresentAddress, kTimeout).has_value());
}

// uses-cert: stamp GOLD 0C58-FAB2-84B0-C68E
TEST(I2cBus, ProbeOfAbsentDeviceIsNacked)
{
    FakeI2cBus bus;
    const auto status = bus.probe(platform_test::kAbsentAddress, kTimeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD 8955-4F81-A182-DF7B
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

// uses-cert: stamp GOLD E628-8B2C-81C8-BE3B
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

// uses-cert: stamp GOLD D460-80D4-3A52-4667
TEST(I2cBus, ReadOfAbsentDeviceIsNackedWithoutByteCount)
{
    FakeI2cBus bus;
    std::vector<std::uint8_t> buffer(platform_test::kValueLength);
    const auto result =
        bus.read(platform_test::kAbsentAddress, buffer, kTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD 4681-4124-975B-C265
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

// uses-cert: stamp GOLD 1135-3242-21C4-20C7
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

// uses-cert: stamp GOLD 5B24-7452-E21A-EF01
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
