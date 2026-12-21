// uses-cert: stamp-file GOLD 39E7-4C83-9290-1B04
/// @file
/// Host tests of the GPIO pin interface, run through its fake.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;

}  // namespace

// uses-cert: stamp GOLD E2D4-82E6-669F-E17F
TEST(GpioPin, StartsFloating)
{
    FakeGpioPin pin;
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD C33E-3B35-513C-3B97
TEST(GpioPin, SetOutputDrivesTheGivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(1).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), 1);
}

// uses-cert: stamp GOLD 0AAF-5CBC-2ECF-B145
TEST(GpioPin, ReleaseReturnsPinToHighZ)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(1).has_value());
    EXPECT_TRUE(pin.releaseToHighZ().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 7342-0671-3ABF-03BE
TEST(GpioPin, ReadLevelOfInputReturnsConfiguredLevel)
{
    FakeGpioPin pin;
    pin.setInputLevel(1);
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, 1);
}

// uses-cert: stamp GOLD 8CE0-77DE-9CE8-0C3D
TEST(GpioPin, ReadLevelOfOutputReturnsDrivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(1).has_value());
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, 1);
}

// uses-cert: stamp GOLD 98E7-DE52-8737-E242
TEST(GpioPin, ForcedErrorIsReturnedAndLeavesStateUnchanged)
{
    FakeGpioPin pin;
    pin.failNext(PlatformError::Busy);
    const auto result = pin.setOutput(1);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Busy);
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(pin.outputLevel(), 0);
}

// uses-cert: stamp GOLD D14F-C111-1092-5DC7
TEST(GpioPin, ForcedErrorAffectsOnlyTheNextCall)
{
    FakeGpioPin pin;
    pin.failNext(PlatformError::Timeout);
    EXPECT_FALSE(pin.releaseToHighZ().has_value());
    EXPECT_TRUE(pin.setOutput(1).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 643D-7248-BBC5-027E
TEST(GpioPin, CallsAreRecordedInOrder)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(1).has_value());
    EXPECT_TRUE(pin.readLevel().has_value());
    EXPECT_TRUE(pin.releaseToHighZ().has_value());
    const std::vector<std::string> expected{
        "setOutput", "readLevel", "releaseToHighZ"};
    EXPECT_EQ(pin.calls(), expected);
}
