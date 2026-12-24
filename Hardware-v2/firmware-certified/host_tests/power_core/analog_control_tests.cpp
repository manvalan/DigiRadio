// uses-cert: stamp-file GOLD 0FB5-41A6-FCD0-C18B
/// @file
/// Host tests of the explicit command control of the analog domain.

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "platform/board_constants.hpp"
#include "power/analog_control.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;
using power::AnalogState;
using power::Refusal;
using power_test::command;
using power_test::kStart;

/// Outcome of a start-up that configured the charger.
const platform::PlatformResult<power::StartupReport> kBootOk{
    power::StartupReport{}};
/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(PlatformError::Nack)};

/// A control over the fake power domain, after a good or a bad start-up.
// uses-cert: stamp GOLD AF96-11EF-20AA-10BC
struct ControlRig {
    // uses-cert: stamp GOLD 7A5F-1A1D-3A80-469A
    explicit ControlRig(
        const platform::PlatformResult<power::StartupReport>& boot = kBootOk)
        : control{domain.gate, power::ChargeSafety::fromBoot(boot),
                  {preference, preset, battery}}
    {
    }

    /// True when the enable line was never driven high and the domain is off.
    // uses-cert: stamp GOLD ABF3-AE4F-B02F-EC6E
    [[nodiscard]] bool stayedOff() const
    {
        return domain.enable.outputLevel() == core::PinLevel::Low &&
               !domain.rails.analogEnabled();
    }

    // uses-cert: stamp GOLD 5011-4A14-9F2B-7830
    [[nodiscard]] AnalogState stateNow() const
    {
        return control.state(kStart).state;
    }

    // uses-cert: stamp GOLD 99A7-9745-53CE-8441
    [[nodiscard]] Refusal refusal() const
    {
        return control.state(kStart).lastRefusal;
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeAnalogPreference preference;
    power::BootPresetLatch preset;
    power::BatteryLatch battery;
    power::AnalogControl control;
};

/// Powers the domain through the gate itself, as a charge-safe control
/// would have done, and drives every analog pin high, so that a turnOff
/// that does nothing leaves them driven.
// uses-cert: stamp GOLD 2567-5BA3-3099-5AF8
void powerOnAndDrivePins(ControlRig& rig)
{
    ASSERT_TRUE(
        rig.domain.gate.enableAnalog(command(), kStart).has_value());
    for (FakeGpioPin& pin : rig.domain.analog.pins) {
        ASSERT_TRUE(pin.setOutput(core::PinLevel::High).has_value());
    }
    ASSERT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::High);
}

/// Checks that every analog pin floats and the enable line is low.
// uses-cert: stamp GOLD BAAA-BFE6-7A07-91B7
void expectDomainShutDown(const ControlRig& rig)
{
    for (const FakeGpioPin& pin : rig.domain.analog.pins) {
        EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    }
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

}  // namespace

// uses-cert: stamp GOLD 39FB-8801-F307-344B
TEST(AnalogControl, ConstructionAndQueriesPowerNothing)
{
    const ControlRig rig;

    EXPECT_EQ(rig.stateNow(), AnalogState::Off);
    EXPECT_EQ(rig.refusal(), Refusal::None);
    EXPECT_TRUE(rig.domain.enable.calls().empty());
}

// uses-cert: stamp GOLD 5B9D-451C-32AC-5A1A
TEST(AnalogControl, BootTurnOffAndAFailedOtaPowerNothing)
{
    ControlRig rig;

    ASSERT_TRUE(rig.domain.gate.bootSafe().has_value());
    rig.domain.gate.lockForOta();
    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    rig.domain.gate.unlockAfterOta();

    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD 3BB0-4B3F-411D-3CCD
TEST(AnalogControl, UnsafeChargeRefusesWithoutTouchingThePin)
{
    ControlRig rig{kBootFailed};

    const auto answer = rig.control.turnOn(command(), kStart);

    EXPECT_EQ(answer.error(), PlatformError::NotPowered);
    EXPECT_EQ(rig.refusal(), Refusal::ChargeNotSafe);
    EXPECT_TRUE(rig.domain.enable.calls().empty());
    EXPECT_EQ(power::ChargeSafety::fromBoot(kBootFailed).failure(),
              PlatformError::Nack);
}

// uses-cert: stamp GOLD 4FC4-5712-1082-1042
TEST(AnalogControl, TurnOffWithUnsafeChargeFloatsPinsAndCutsPower)
{
    ControlRig rig{kBootFailed};
    powerOnAndDrivePins(rig);

    EXPECT_TRUE(rig.control.turnOff(command()).has_value());

    expectDomainShutDown(rig);
}

// uses-cert: stamp GOLD 566B-E781-7D4A-EAD3
TEST(AnalogControl, TurnOffDuringAnOtaFloatsPinsAndCutsPower)
{
    ControlRig rig{kBootFailed};
    powerOnAndDrivePins(rig);
    rig.domain.gate.lockForOta();

    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    rig.domain.gate.unlockAfterOta();

    expectDomainShutDown(rig);
}

// uses-cert: stamp GOLD 5CF7-1370-4B8E-6DC4
TEST(AnalogControl, AnOtaRefusesTurnOnButNotTurnOff)
{
    ControlRig rig;
    rig.domain.gate.lockForOta();

    const auto answer = rig.control.turnOn(command(), kStart);

    EXPECT_EQ(answer.error(), PlatformError::OtaInProgress);
    EXPECT_EQ(rig.refusal(), Refusal::Ota);
    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    EXPECT_EQ(rig.refusal(), Refusal::Ota);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD A13B-E710-7424-C102
TEST(AnalogControl, APinErrorIsReturnedAndRemembered)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);

    const auto answer = rig.control.turnOn(command(), kStart);

    EXPECT_EQ(answer.error(), PlatformError::Driver);
    EXPECT_EQ(rig.refusal(), Refusal::PinError);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD 4821-6F9D-33D1-B338
TEST(AnalogControl, AnAcceptedTurnOnForgetsTheRefusal)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);
    ASSERT_FALSE(rig.control.turnOn(command(), kStart).has_value());

    ASSERT_TRUE(rig.control.turnOn(command(), kStart).has_value());

    EXPECT_EQ(rig.refusal(), Refusal::None);
}

// uses-cert: stamp GOLD 9928-BA35-59F6-E71F
TEST(AnalogControl, StateGoesFromOffToSettlingToOnAndBack)
{
    ControlRig rig;
    ASSERT_TRUE(rig.control.turnOn(command(), kStart).has_value());
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::High);
    EXPECT_EQ(rig.stateNow(), AnalogState::Settling);

    const auto later = kStart + platform::kAnalogSettle;
    EXPECT_EQ(rig.control.state(later).state, AnalogState::On);

    ASSERT_TRUE(rig.control.turnOff(command()).has_value());
    EXPECT_EQ(rig.control.state(later).state, AnalogState::Off);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD A817-5266-5A90-5F77
TEST(AnalogControl, StatesAndRefusalsHaveTheirHealthNames)
{
    EXPECT_STREQ(power::textOf(AnalogState::Off), "off");
    EXPECT_STREQ(power::textOf(AnalogState::Settling), "settling");
    EXPECT_STREQ(power::textOf(AnalogState::On), "on");
    EXPECT_STREQ(power::textOf(Refusal::None), "none");
    EXPECT_STREQ(power::textOf(Refusal::ChargeNotSafe), "charge_not_safe");
    EXPECT_STREQ(power::textOf(Refusal::Ota), "ota");
    EXPECT_STREQ(power::textOf(Refusal::PinError), "pin_error");
    EXPECT_STREQ(power::textOf(Refusal::PresetSpent), "preset_spent");
}

// uses-cert: stamp GOLD 75B2-F33E-31FF-9C64
TEST(AnalogControl, RefusesAPowerOnWhileTheBatteryIsCritical)
{
    ControlRig rig;
    rig.battery.note(power::BatteryState::Critical);
    const auto refused = rig.control.turnOn(command(), kStart);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), PlatformError::BatteryCritical);
    EXPECT_EQ(rig.refusal(), Refusal::BatteryCritical);
    EXPECT_STREQ(power::textOf(Refusal::BatteryCritical),
                 "battery_critical");
    EXPECT_TRUE(rig.stayedOff());
    rig.battery.note(power::BatteryState::Low);
    EXPECT_TRUE(rig.control.turnOn(command(), kStart).has_value());
}
