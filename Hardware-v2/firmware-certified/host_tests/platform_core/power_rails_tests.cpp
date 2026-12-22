// uses-cert: stamp-file GOLD FE4E-5AD7-3CC2-1CA8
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
using platform_test::kExpectedHalfRangeMs;
using platform_test::kPastWrapMs;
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

/// Whether code outside the gate can call enableAnalog().
template <typename T>
// uses-cert: stamp GOLD 297F-4BC8-F82D-1DC0
concept CanEnableDirectly = requires(T& rails) {
    rails.enableAnalog(kCommand, kPowerOnMs);
};

// Only the gate may switch the domain: it floats the analog pins before
// cutting the power and refuses to power on during an OTA.
static_assert(!CanEnableDirectly<PowerRails>);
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

// uses-cert: stamp GOLD E7D4-F7CF-B56F-37F2
TEST(PowerRails, EnableDrivesTheLineHigh)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(pin.outputLevel(), 1);
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD E939-0E9A-C5CA-3D9E
TEST(PowerRails, FailedEnableLeavesTheDomainOff)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    pin.failNext(PlatformError::Driver);
    const auto result = gate.enableAnalog(kCommand, kPowerOnMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD C520-EE05-1359-5425
TEST(PowerRails, SettledOnlyAfterTheSettleTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_FALSE(rails.settled(kPowerOnMs));
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rails.settled(kPowerOnMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD E05B-F32D-601B-8749
TEST(PowerRails, SettleTimeSurvivesTheClockWrap)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kNearWrapMs).has_value());
    EXPECT_FALSE(rails.settled(kNearWrapMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kNearWrapMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD A8B6-2D6E-4992-2C2A
TEST(PowerRails, SecondEnableKeepsTheFirstTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(gate.enableAnalog(kCommand, kLaterEnableMs).has_value());
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD F1E1-665B-75C0-30B1
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(gate.shutDown().has_value());
    EXPECT_EQ(pin.outputLevel(), 0);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 9F2A-8008-EDF5-ED15
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(gate.shutDown().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD EDEB-6ABD-7A67-EA39
TEST(PowerRails, AReadingFromBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rails.settled(kPowerOnMs - 1));
    EXPECT_FALSE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs - 1));
}

// uses-cert: stamp GOLD F73E-7DF8-101F-75B6
TEST(PowerRails, StaysSettledAcrossAFullClockWrap)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs));
    // One millisecond short of a whole turn of the clock, then past it.
    EXPECT_TRUE(rails.settled(kPowerOnMs - 1));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kPastWrapMs));
}

// uses-cert: stamp GOLD 5798-69AD-CDC2-83EB
TEST(PowerRails, ANewPowerOnMustSettleAgain)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, analog.list};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
    ASSERT_TRUE(gate.shutDown().has_value());
    ASSERT_TRUE(gate.enableAnalog(kCommand, kLaterEnableMs).has_value());
    EXPECT_FALSE(rails.settled(kLaterEnableMs));
    EXPECT_TRUE(rails.settled(kLaterEnableMs + kExpectedSettleMs));
}
