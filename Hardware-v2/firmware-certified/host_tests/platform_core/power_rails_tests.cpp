// uses-cert: stamp-file GOLD 5ADB-E342-3E09-69DA
/// @file
/// Host tests of the power rails, run through the GPIO pin fake.

#include <gtest/gtest.h>

#include "../boot_core/fake_restart_pending.hpp"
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

// uses-cert: stamp GOLD 523B-8EF6-CFED-54AA
TEST(PowerRails, ForceOffDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_TRUE(gate.bootSafe().has_value());
    EXPECT_EQ(pin.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 16C1-2D94-3C89-0989
TEST(PowerRails, EnableDrivesTheLineHigh)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::High);
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD ACA4-BD09-EDAF-08CA
TEST(PowerRails, FailedEnableLeavesTheDomainOff)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    pin.failNext(PlatformError::Driver);
    const auto result = gate.enableAnalog(kCommand, kPowerOn);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD D8BD-94F5-F1F8-32B1
TEST(PowerRails, SettledOnlyAfterTheSettleTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_FALSE(rails.settled(kPowerOn));
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn + kExpectedSettle - kOneMs));
    EXPECT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
}

// uses-cert: stamp GOLD 1493-BA09-1493-04BB
TEST(PowerRails, SecondEnableKeepsTheFirstTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(gate.enableAnalog(kCommand, kLaterEnable).has_value());
    EXPECT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
}

// uses-cert: stamp GOLD F537-427B-38B8-F376
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(gate.shutDown().has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 135D-B2C1-322A-1D0A
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(gate.shutDown().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 4DD8-1315-580B-9170
TEST(PowerRails, AReadingFromBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn - kOneMs));
}

/// Further back than the settle time: a distance is not an elapsed time.
// uses-cert: stamp GOLD 9005-D391-AA4B-A672
TEST(PowerRails, AReadingFarBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_FALSE(rails.settled(kPowerOn - kExpectedSettle - kOneMs));
}

// uses-cert: stamp GOLD FE55-1EDC-1007-D633
TEST(PowerRails, IsSettledAtAnyLaterReadingOfTheClock)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    EXPECT_TRUE(rails.settled(kPowerOn + kFourWeeks));
    EXPECT_TRUE(rails.settled(kPowerOn + kTurnOf32Bits));
}

// uses-cert: stamp GOLD 5736-3B88-F62B-4A0B
TEST(PowerRails, ANewPowerOnMustSettleAgain)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source),
                    fakes::kNoRestart};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOn).has_value());
    ASSERT_TRUE(rails.settled(kPowerOn + kExpectedSettle));
    ASSERT_TRUE(gate.shutDown().has_value());
    ASSERT_TRUE(gate.enableAnalog(kCommand, kLaterEnable).has_value());
    EXPECT_FALSE(rails.settled(kLaterEnable));
    EXPECT_TRUE(rails.settled(kLaterEnable + kExpectedSettle));
}
