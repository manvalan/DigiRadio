// uses-cert: stamp-file GOLD DFD5-5E81-6C2A-1112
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
using platform_test::kExpectedSettleMs;
using platform_test::kExpectedHalfRangeMs;
using platform_test::kPastWrapMs;
using platform_test::kLaterEnableMs;
using platform_test::kNearWrapMs;
using platform_test::kPowerOnMs;

const ExplicitCommand kCommand =
    CommandAuthority::fromCommand(
        CommandKeyForTests::make(), CommandSource::Http);

/// Whether code outside the gate can call forceOff().
template <typename T>
// uses-cert: stamp GOLD 4EE9-888A-0B0E-33BF
concept CanForceOffDirectly = requires(T& rails) { rails.forceOff(); };

/// Whether code outside the gate can call enableAnalog().
template <typename T>
// uses-cert: stamp GOLD B043-E69C-8E7F-551F
concept CanEnableDirectly = requires(T& rails) {
    rails.enableAnalog(kCommand, kPowerOnMs);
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

// uses-cert: stamp GOLD CA3D-9EC8-DA07-424A
TEST(PowerRails, EnableDrivesTheLineHigh)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::High);
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 361F-1851-1926-97C6
TEST(PowerRails, FailedEnableLeavesTheDomainOff)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    pin.failNext(PlatformError::Driver);
    const auto result = gate.enableAnalog(kCommand, kPowerOnMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Driver);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 52EB-46FD-FB4F-9564
TEST(PowerRails, SettledOnlyAfterTheSettleTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_FALSE(rails.settled(kPowerOnMs));
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rails.settled(kPowerOnMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD 5E8F-AF7C-C76C-8AA7
TEST(PowerRails, SettleTimeSurvivesTheClockWrap)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kNearWrapMs).has_value());
    EXPECT_FALSE(rails.settled(kNearWrapMs + kExpectedSettleMs - 1));
    EXPECT_TRUE(rails.settled(kNearWrapMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD AC6D-5308-0791-0491
TEST(PowerRails, SecondEnableKeepsTheFirstTime)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(gate.enableAnalog(kCommand, kLaterEnableMs).has_value());
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
}

// uses-cert: stamp GOLD B10A-7E5C-052D-F540
TEST(PowerRails, DisableDrivesTheLineLow)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_TRUE(gate.shutDown().has_value());
    EXPECT_EQ(pin.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 5841-9535-7880-964F
TEST(PowerRails, FailedDisableKeepsTheDomainOn)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    EXPECT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    pin.failNext(PlatformError::Driver);
    EXPECT_FALSE(gate.shutDown().has_value());
    EXPECT_TRUE(rails.analogEnabled());
}

// uses-cert: stamp GOLD 04E8-930D-9214-FBFE
TEST(PowerRails, AReadingFromBeforePowerOnIsNotSettled)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    EXPECT_FALSE(rails.settled(kPowerOnMs - 1));
    EXPECT_FALSE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs - 1));
}

// uses-cert: stamp GOLD B977-B4A4-3F9D-CC73
TEST(PowerRails, StaysSettledAcrossAFullClockWrap)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kExpectedHalfRangeMs));
    // One millisecond short of a whole turn of the clock, then past it.
    EXPECT_TRUE(rails.settled(kPowerOnMs - 1));
    EXPECT_TRUE(rails.settled(kPowerOnMs + kPastWrapMs));
}

// uses-cert: stamp GOLD 75F2-AC95-8EC1-171F
TEST(PowerRails, ANewPowerOnMustSettleAgain)
{
    FakeGpioPin pin;
    PowerRails rails{pin};
    FakeAnalogPins analog;
    AnalogGate gate{rails, AnalogPins::fromSource(analog.source)};
    ASSERT_TRUE(gate.enableAnalog(kCommand, kPowerOnMs).has_value());
    ASSERT_TRUE(rails.settled(kPowerOnMs + kExpectedSettleMs));
    ASSERT_TRUE(gate.shutDown().has_value());
    ASSERT_TRUE(gate.enableAnalog(kCommand, kLaterEnableMs).has_value());
    EXPECT_FALSE(rails.settled(kLaterEnableMs));
    EXPECT_TRUE(rails.settled(kLaterEnableMs + kExpectedSettleMs));
}
