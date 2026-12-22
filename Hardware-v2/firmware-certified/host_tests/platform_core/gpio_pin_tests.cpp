// uses-cert: stamp-file GOLD B0DA-296A-597A-D96C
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

// uses-cert: stamp GOLD 15FB-A2A4-425A-2EF9
TEST(GpioPin, SetOutputDrivesTheGivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::High);
}

// uses-cert: stamp GOLD 215C-AC24-9692-2A21
TEST(GpioPin, ReleaseReturnsPinToHighZ)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_TRUE(pin.releaseToHighZ().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
}

// uses-cert: stamp GOLD 0E39-83AE-D9F8-17D0
TEST(GpioPin, ReadLevelOfInputReturnsConfiguredLevel)
{
    FakeGpioPin pin;
    pin.setInputLevel(core::PinLevel::High);
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, core::PinLevel::High);
}

// uses-cert: stamp GOLD A4EC-FA44-B198-CED6
TEST(GpioPin, ReadLevelOfOutputReturnsDrivenLevel)
{
    FakeGpioPin pin;
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    const auto level = pin.readLevel();
    ASSERT_TRUE(level.has_value());
    EXPECT_EQ(*level, core::PinLevel::High);
}

// uses-cert: stamp GOLD AEEA-A49D-3D57-F372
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

// uses-cert: stamp GOLD CC09-A5BA-1791-E94D
TEST(GpioPin, ForcedErrorAffectsOnlyTheNextCall)
{
    FakeGpioPin pin;
    pin.failNext(PlatformError::Timeout);
    EXPECT_FALSE(pin.releaseToHighZ().has_value());
    EXPECT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
}

// uses-cert: stamp GOLD 2777-A30A-4234-6798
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
