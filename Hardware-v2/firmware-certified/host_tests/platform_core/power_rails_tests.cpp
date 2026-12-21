// uses-cert: stamp-file GOLD 5FBE-A23F-4020-6FE5
/// @file
/// Host tests of the power rails, run through the GPIO pin fake.

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "platform/explicit_command.hpp"
#include "platform/power_rails.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::CommandSource;
using platform::ExplicitCommand;
using platform::PlatformError;
using platform::PowerRails;
using platform_test::FakeGpioPin;
using platform_test::kExpectedSettleMs;
using platform_test::kLaterEnableMs;
using platform_test::kNearWrapMs;
using platform_test::kPowerOnMs;

const ExplicitCommand kCommand{CommandSource::Http};

}  // namespace

// uses-cert: stamp GOLD 0970-B8C4-1034-3A04
TEST(PowerRails, StartsOffWithoutTouchingThePin)
{
    FakeGpioPin pin;
    const PowerRails rails{pin};
    EXPECT_FALSE(rails.analogEnabled());
    EXPECT_TRUE(pin.calls().empty());
}

// uses-cert: stamp GOLD 3428-516C-4B32-60CB
TEST(PowerRails, ForceOffDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.forceOff().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), 0);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 2C54-163F-6E25-488D
TEST(PowerRails, EnableDrivesTheLineHigh)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(pin.outputLevel(), 1);
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 1C07-3559-A6C1-389F
TEST(PowerRails, FailedEnableLeavesTheDomainOff)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    pin.failNext(PlatformError::Driver);
    const auto result = rails.enableAnalog(kCommand, kPowerOnMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 1435-C6C4-8DA7-E4BB
TEST(PowerRails, SettledOnlyAfterTheSettleTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_FALSE(rails.settled(kPowerOnMs));
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rails.settled(kPowerOnMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD A613-5B13-E787-C7ED
TEST(PowerRails, SettleTimeSurvivesTheClockWrap)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kNearWrapMs).has_value());
    EXPECT_FALSE(rails.settled(kNearWrapMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kNearWrapMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD 5CA8-97D0-F454-4806
TEST(PowerRails, SecondEnableKeepsTheFirstTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(rails.enableAnalog(kCommand, kLaterEnableMs).has_value());
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD 2054-BDA6-492D-0C40
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(rails.disableAnalog().has_value());
    EXPECT_EQ(pin.outputLevel(), 0);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD D480-9C9A-76C0-D953
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(rails.disableAnalog().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}
