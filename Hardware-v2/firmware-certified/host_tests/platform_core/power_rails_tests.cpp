// uses-cert: stamp-file GOLD 65CB-8BC9-3CF7-0F87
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
using platform::AnalogPins;
using platform::CommandAuthority;
using platform_test::CommandKeyForTests;
using platform::CommandSource;
using platform::ExplicitCommand;
using platform::PlatformError;
using platform::PowerRails;
using platform_test::FakeAnalogPins;
using platform_test::FakeGpioPin;
using platform_test::kExpectedSettle;
using platform_test::kFourWeeks;
using platform_test::kLaterEnable;
using platform_test::kOneMs;
using platform_test::kPowerOn;
using platform_test::kTurnOf32Bits;

const ExplicitCommand kCommand =
    CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Http);

/// Whether code outside the gate can call forceOff().
template <typename T>
// uses-cert: stamp GOLD 4EE9-888A-0B0E-33BF
concept CanForceOffDirectly = requires(T& rails) { rails.forceOff(); };

/// Whether code outside the gate can call enableAnalog().
template <typename T>
// uses-cert: stamp GOLD B3BB-BC2B-F61C-EA91
concept CanEnableDirectly = requires(T& rails) {
    rails.enableAnalog(kCommand, kPowerOn);
};

// Only the gate may switch the domain: it floats the analog pins before
// cutting the power and refuses to power on during an OTA.
static_assert(!CanEnableDirectly<PowerRails>);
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

// uses-cert: stamp GOLD 8986-96E2-730A-E68B
TEST(PowerRails, ForceOffDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.bootSafe().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD F611-4597-9B6F-4EB0
TEST(PowerRails, EnableDrivesTheLineHigh)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::High);
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD A8E4-1B10-7662-862A
TEST(PowerRails, FailedEnableLeavesTheDomainOff)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    pin.failNext(PlatformError::Driver);
    const auto result = gate.enableAnalog(kCommand, kPowerOn);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD ABFA-658D-535B-56AD
TEST(PowerRails, SettledOnlyAfterTheSettleTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_FALSE(rails.settled(kPowerOn));
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn + kExpectedSettle - kOneMs));
    EXPECT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
}

// uses-cert: stamp GOLD F774-4225-6863-5131
TEST(PowerRails, SecondEnableKeepsTheFirstTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(gate.enableAnalog(kCommand, kLaterEnable).has_value());
    EXPECT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
}

// uses-cert: stamp GOLD CF08-E13E-EEFC-13BE
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(gate.shutDown().has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD CA85-7819-AF13-3C17
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(gate.shutDown().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD F864-3E63-B97E-BA57
TEST(PowerRails, AReadingFromBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn - kOneMs));
}

/// Further back than the settle time: a distance is not an elapsed time.
// uses-cert: stamp GOLD 381D-6DDF-2F7E-3EAC
TEST(PowerRails, AReadingFarBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn - kExpectedSettle - kOneMs));
}

// uses-cert: stamp GOLD BFD7-6151-091A-FE1E
TEST(PowerRails, IsSettledAtAnyLaterReadingOfTheClock)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(rails.settled(kPowerOn + kFourWeeks));
    EXPECT_TRUE(rails.settled(kPowerOn + kTurnOf32Bits));
}

// uses-cert: stamp GOLD CDBB-69F8-B6CB-FCD6
TEST(PowerRails, ANewPowerOnMustSettleAgain)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    ASSERT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
    ASSERT_TRUE(gate.shutDown().has_value());
    ASSERT_TRUE(gate.enableAnalog(kCommand, kLaterEnable).has_value());
    EXPECT_FALSE(rails.settled(kLaterEnable));
    EXPECT_TRUE(rails.settled(kLaterEnable + kExpectedSettle));
}
