// uses-cert: stamp-file GOLD C286-736C-96A1-561D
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
// uses-cert: stamp GOLD 13A1-E498-447B-5D1F
struct ControlRig {
    // uses-cert: stamp GOLD 0133-6907-2978-E2B6
    explicit ControlRig(
        const platform::PlatformResult<power::StartupReport>& boot = kBootOk)
        : control{domain.gate, power::ChargeSafety::fromBoot(boot),
                  {preference, preset, battery}}
    {
    }

    /// True when the enable line was never driven high and the domain is off.
    // uses-cert: stamp GOLD 0FFC-2BF5-3C7D-3DA3
    [[nodiscard]] bool stayedOff() const
    {
        return domain.enable.outputLevel() == core::PinLevel::Low &&
               !domain.rails.analogEnabled();
    }

    // uses-cert: stamp GOLD 1655-5F4C-FE22-FA92
    [[nodiscard]] AnalogState stateNow() const
    {
        return control.state(kStart).state;
    }

    // uses-cert: stamp GOLD 8649-6268-B905-F1E8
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
// uses-cert: stamp GOLD 52E0-2D03-A321-8F1E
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
// uses-cert: stamp GOLD EC59-E84C-AA2F-6A36
void expectDomainShutDown(const ControlRig& rig)
{
    for (const FakeGpioPin& pin : rig.domain.analog.pins) {
        EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    }
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::Low);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

}  // namespace

// uses-cert: stamp GOLD 3985-16AF-7EF1-52C4
TEST(AnalogControl, ConstructionAndQueriesPowerNothing)
{
    const ControlRig rig;

    EXPECT_EQ(rig.stateNow(), AnalogState::Off);
    EXPECT_EQ(rig.refusal(), Refusal::None);
    EXPECT_TRUE(rig.domain.enable.calls().empty());
}

// uses-cert: stamp GOLD 4CB3-A45E-801D-EB6C
TEST(AnalogControl, BootTurnOffAndAFailedOtaPowerNothing)
{
    ControlRig rig;

    ASSERT_TRUE(rig.domain.gate.bootSafe().has_value());
    rig.domain.gate.lockForOta();
    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    rig.domain.gate.unlockAfterOta();

    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD 6307-13C9-6999-2C6E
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

// uses-cert: stamp GOLD 7138-EDBB-F45D-62BF
TEST(AnalogControl, TurnOffWithUnsafeChargeFloatsPinsAndCutsPower)
{
    ControlRig rig{kBootFailed};
    powerOnAndDrivePins(rig);

    EXPECT_TRUE(rig.control.turnOff(command()).has_value());

    expectDomainShutDown(rig);
}

// uses-cert: stamp GOLD A1D1-9B45-18B7-035C
TEST(AnalogControl, TurnOffDuringAnOtaFloatsPinsAndCutsPower)
{
    ControlRig rig{kBootFailed};
    powerOnAndDrivePins(rig);
    rig.domain.gate.lockForOta();

    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    rig.domain.gate.unlockAfterOta();

    expectDomainShutDown(rig);
}

// uses-cert: stamp GOLD D965-6105-E2E6-7C2A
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

// uses-cert: stamp GOLD DC5D-4D41-86A3-CA62
TEST(AnalogControl, APinErrorIsReturnedAndRemembered)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);

    const auto answer = rig.control.turnOn(command(), kStart);

    EXPECT_EQ(answer.error(), PlatformError::Driver);
    EXPECT_EQ(rig.refusal(), Refusal::PinError);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD 15EE-E270-39C2-B257
TEST(AnalogControl, AnAcceptedTurnOnForgetsTheRefusal)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);
    ASSERT_FALSE(rig.control.turnOn(command(), kStart).has_value());

    ASSERT_TRUE(rig.control.turnOn(command(), kStart).has_value());

    EXPECT_EQ(rig.refusal(), Refusal::None);
}

// uses-cert: stamp GOLD 629B-C382-F3B2-7DCB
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

// uses-cert: stamp GOLD 5CB9-7C9F-C1A2-9D24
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

// uses-cert: stamp GOLD 89B6-6D09-65D0-6B4A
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

// The preset of the boot powers nothing while a restart is pending, and is
// not spent by the refusal.
// uses-cert: stamp GOLD 9E9E-2D61-8D79-721C
TEST(AnalogControl, APendingRestartRefusesTheBootPreset)
{
    ControlRig rig;
    rig.domain.restart.value = core::RestartPending::Yes;

    const auto answer = rig.control.turnOn(
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::UserPreset),
        kStart);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::RestartPending);
    EXPECT_EQ(rig.refusal(), Refusal::RestartPending);
    EXPECT_STREQ(power::textOf(rig.refusal()), "restart_pending");
    EXPECT_TRUE(rig.domain.enable.calls().empty());
    EXPECT_FALSE(rig.preset.spent());
}

// The turn-off of a person is always taken.
// uses-cert: stamp GOLD 3C55-3D1C-C03A-CD56
TEST(AnalogControl, TurnsOffWithARestartPending)
{
    ControlRig rig;
    powerOnAndDrivePins(rig);
    rig.domain.restart.value = core::RestartPending::Yes;

    EXPECT_TRUE(rig.control.turnOff(command()).has_value());

    expectDomainShutDown(rig);
}
