// uses-cert: stamp-file GOLD 70FB-B1BC-8864-EFC2
/// @file
/// Host tests of the power rails, run through the GPIO pin fake.

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_gpio_pin.hpp"
#include "gate_rig.hpp"
#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/power_rails.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::AnalogGate;
using platform::CommandAuthority;
using platform_test::CommandKeyForTests;
using platform::CommandSource;
using platform::ExplicitCommand;
using platform::PlatformError;
using platform::PowerRails;
using platform_test::FakeAnalogPins;
using platform_test::FakeGpioPin;
using platform_test::kExpectedSettleMs;
using platform_test::kLaterEnableMs;
using platform_test::kNearWrapMs;
using platform_test::kPowerOnMs;

const ExplicitCommand kCommand =
    CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Http);

/// Whether code outside the gate can call disableAnalog().
template <typename T>
// uses-cert: stamp GOLD F288-F4D1-F951-CF93
concept CanDisableDirectly = requires(T& rails) { rails.disableAnalog(); };

/// Whether code outside the gate can call forceOff().
template <typename T>
// uses-cert: stamp GOLD EA26-E10D-CD2A-B2F6
concept CanForceOffDirectly = requires(T& rails) { rails.forceOff(); };

// Only the gate may cut the power: it floats the analog pins first.
static_assert(!CanDisableDirectly<PowerRails>);
static_assert(!CanForceOffDirectly<PowerRails>);

}  // namespace

// uses-cert: stamp GOLD 0970-B8C4-1034-3A04
TEST(PowerRails, StartsOffWithoutTouchingThePin)
{
    FakeGpioPin pin;
    const PowerRails rails{pin};
    EXPECT_FALSE(rails.analogEnabled());
    EXPECT_TRUE(pin.calls().empty());
}

// uses-cert: stamp GOLD F44A-5187-41D2-52E8
TEST(PowerRails, ForceOffDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.bootSafe().has_value());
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

// uses-cert: stamp GOLD ED6E-F3EA-4D25-E18D
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.shutDown().has_value());
    EXPECT_EQ(pin.outputLevel(), 0);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD EE34-CD03-1FAC-E8D8
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    EXPECT_TRUE(rails.enableAnalog(kCommand, kPowerOnMs).has_value());
    pin.failNext(PlatformError::Driver);
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_FALSE(gate.shutDown().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}
