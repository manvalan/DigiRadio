// uses-cert: stamp-file GOLD 4072-9FD0-EFAD-CDB2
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
// uses-cert: stamp GOLD 875A-E650-86FD-57EE
concept CanForceOffDirectly = requires(T& rails) { rails.forceOff(); };

/// Whether code outside the gate can call enableAnalog().
template <typename T>
// uses-cert: stamp GOLD 936D-AA11-396B-05B6
concept CanEnableDirectly = requires(T& rails) {
    rails.enableAnalog(kCommand, kPowerOn);
};

// Only the gate may switch the domain: it floats the analog pins before
// cutting the power and refuses to power on during an OTA.
static_assert(!CanEnableDirectly<PowerRails>);
static_assert(!CanForceOffDirectly<PowerRails>);

}  // namespace

// uses-cert: stamp GOLD A963-E9CC-8898-1901
TEST(PowerRails, StartsOffWithoutTouchingThePin)
{
    FakeGpioPin pin;
    const PowerRails rails{pin};
    EXPECT_FALSE(rails.analogEnabled());
    EXPECT_TRUE(pin.calls().empty());
}

// uses-cert: stamp GOLD D9CB-FDDC-B098-BE5E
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

// uses-cert: stamp GOLD 40D4-7582-65F0-81AC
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

// uses-cert: stamp GOLD D88A-476D-EE0C-2A32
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

// uses-cert: stamp GOLD 1180-FB5B-F8A1-14A0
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

// uses-cert: stamp GOLD 8E95-5371-4787-A348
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

// uses-cert: stamp GOLD 1513-52AF-1DC9-629E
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

// uses-cert: stamp GOLD 179C-120B-7BEE-E1DE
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

// uses-cert: stamp GOLD 9A52-050D-9E36-E1CD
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
// uses-cert: stamp GOLD 8C80-CCB1-AA32-4C3C
TEST(PowerRails, AReadingFarBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn - kExpectedSettle - kOneMs));
}

// uses-cert: stamp GOLD 54D5-3FE4-B42F-3AA7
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

// uses-cert: stamp GOLD 529E-B6C3-F712-DDFE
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
