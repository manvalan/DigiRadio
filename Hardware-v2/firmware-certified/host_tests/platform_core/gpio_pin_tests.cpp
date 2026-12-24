// uses-cert: stamp-file GOLD 1C17-FD50-2F94-7FF1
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

// uses-cert: stamp GOLD 6A12-5C5A-F242-7476
TEST(GpioPin, StartsFloating)
{
    FakeGpioPin pin;
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD D592-5A6A-F478-08A6
TEST(GpioPin, SetOutputDrivesTheGivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 5281-93C2-BEF8-589D
TEST(GpioPin, ReleaseReturnsPinToHighZ)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_TRUE(pin.releaseToHighZ().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD F68F-CB74-87DE-A652
TEST(GpioPin, ReadLevelOfInputReturnsConfiguredLevel)
{
    FakeGpioPin pin;
    pin.setInputLevel(core::PinLevel::High);
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, core::PinLevel::High);
}

// uses-cert: stamp GOLD 605B-0DAD-07D4-38B9
TEST(GpioPin, ReadLevelOfOutputReturnsDrivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, core::PinLevel::High);
}

// uses-cert: stamp GOLD 12FE-2C00-E061-3979
TEST(GpioPin, ForcedErrorIsReturnedAndLeavesStateUnchanged)
{
    FakeGpioPin pin;
    pin.failNext(PlatformError::Busy);
    const auto result = pin.setOutput(core::PinLevel::High);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Busy);
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
}

// uses-cert: stamp GOLD 4503-1F2B-A5F1-038B
TEST(GpioPin, ForcedErrorAffectsOnlyTheNextCall)
{
    FakeGpioPin pin;
    pin.failNext(PlatformError::Timeout);
    EXPECT_FALSE(pin.releaseToHighZ().has_value());
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 7F92-8986-10DD-C7BF
TEST(GpioPin, CallsAreRecordedInOrder)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_TRUE(pin.readLevel().has_value());
    EXPECT_TRUE(pin.releaseToHighZ().has_value());
    const std::vector<std::string> expected{
        "setOutput", "readLevel", "releaseToHighZ"};
    EXPECT_EQ(pin.calls(), expected);
}
