// uses-cert: stamp-file GOLD CBE1-BE69-8284-A1EF
/// @file
/// Host tests of the explicit command control of the analog domain.

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "platform/board_constants.hpp"
#include "power/analog_control.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;
using power::AnalogState;
using power::Refusal;
using power_test::kStartMs;

/// Outcome of a start-up that configured the charger.
const platform::PlatformResult<power::StartupReport> kBootOk{
    power::StartupReport{}};
/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(PlatformError::Nack)};

/// A command as a person would send it.
// uses-cert: stamp GOLD B4A0-B3F1-03E4-853A
platform::ExplicitCommand command()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
}

/// A control over the fake power domain, after a good or a bad start-up.
// uses-cert: stamp GOLD 6635-764C-206B-8632
struct ControlRig {
    // uses-cert: stamp GOLD 84D8-F8A2-866D-0BC7
    explicit ControlRig(
        const platform::PlatformResult<power::StartupReport>& boot = kBootOk)
        : control{domain.gate, power::ChargeSafety::fromBoot(boot),
                  preference}
    {
    }

    /// True when the enable line was never driven high and the domain is off.
    // uses-cert: stamp GOLD C740-E7CA-7601-C73D
    [[nodiscard]] bool stayedOff() const
    {
        return domain.enable.outputLevel() == 0 &&
               !domain.rails.analogEnabled();
    }

    // uses-cert: stamp GOLD E508-CEFF-0A74-8E17
    [[nodiscard]] AnalogState stateNow() const
    {
        return control.state(kStartMs).state;
    }

    // uses-cert: stamp GOLD 4240-B8F7-CEEC-19EA
    [[nodiscard]] Refusal refusal() const
    {
        return control.state(kStartMs).lastRefusal;
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeAnalogPreference preference;
    power::AnalogControl control;
};

/// Powers the domain through the gate itself, as a charge-safe control
/// would have done, and drives every analog pin high, so that a turnOff
/// that does nothing leaves them driven.
// uses-cert: stamp GOLD 1D25-8532-7D1B-0E3E
void powerOnAndDrivePins(ControlRig& rig)
{
    ASSERT_TRUE(
        rig.domain.gate.enableAnalog(command(), kStartMs).has_value());
    for (FakeGpioPin& pin : rig.domain.analog.pins) {
        ASSERT_TRUE(pin.setOutput(1).has_value());
    }
    ASSERT_EQ(rig.domain.enable.outputLevel(), 1);
}

/// Checks that every analog pin floats and the enable line is low.
// uses-cert: stamp GOLD D647-E656-4D07-BC18
void expectDomainShutDown(const ControlRig& rig)
{
    for (const FakeGpioPin& pin : rig.domain.analog.pins) {
        EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    }
    EXPECT_EQ(rig.domain.enable.outputLevel(), 0);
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

// uses-cert: stamp GOLD 7CB8-8CC2-8418-65FD
TEST(AnalogControl, UnsafeChargeRefusesWithoutTouchingThePin)
{
    ControlRig rig{kBootFailed};

    const auto answer = rig.control.turnOn(command(), kStartMs);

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

// uses-cert: stamp GOLD B3A7-30C1-4BF3-C770
TEST(AnalogControl, AnOtaRefusesTurnOnButNotTurnOff)
{
    ControlRig rig;
    rig.domain.gate.lockForOta();

    const auto answer = rig.control.turnOn(command(), kStartMs);

    EXPECT_EQ(answer.error(), PlatformError::OtaInProgress);
    EXPECT_EQ(rig.refusal(), Refusal::Ota);
    EXPECT_TRUE(rig.control.turnOff(command()).has_value());
    EXPECT_EQ(rig.refusal(), Refusal::Ota);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD F761-5184-CED2-402D
TEST(AnalogControl, APinErrorIsReturnedAndRemembered)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);

    const auto answer = rig.control.turnOn(command(), kStartMs);

    EXPECT_EQ(answer.error(), PlatformError::Driver);
    EXPECT_EQ(rig.refusal(), Refusal::PinError);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD 9753-F69B-A109-894C
TEST(AnalogControl, AnAcceptedTurnOnForgetsTheRefusal)
{
    ControlRig rig;
    rig.domain.enable.failNext(PlatformError::Driver);
    ASSERT_FALSE(rig.control.turnOn(command(), kStartMs).has_value());

    ASSERT_TRUE(rig.control.turnOn(command(), kStartMs).has_value());

    EXPECT_EQ(rig.refusal(), Refusal::None);
}

// uses-cert: stamp GOLD 304A-4ADD-2495-BDD2
TEST(AnalogControl, StateGoesFromOffToSettlingToOnAndBack)
{
    ControlRig rig;
    ASSERT_TRUE(rig.control.turnOn(command(), kStartMs).has_value());
    EXPECT_EQ(rig.domain.enable.outputLevel(), 1);
    EXPECT_EQ(rig.stateNow(), AnalogState::Settling);

    const auto later = kStartMs + platform::kAnalogSettleMs;
    EXPECT_EQ(rig.control.state(later).state, AnalogState::On);

    ASSERT_TRUE(rig.control.turnOff(command()).has_value());
    EXPECT_EQ(rig.control.state(later).state, AnalogState::Off);
    EXPECT_TRUE(rig.stayedOff());
}

// uses-cert: stamp GOLD A35A-C9F6-4533-EB13
TEST(AnalogControl, StatesAndRefusalsHaveTheirHealthNames)
{
    EXPECT_STREQ(power::textOf(AnalogState::Off), "off");
    EXPECT_STREQ(power::textOf(AnalogState::Settling), "settling");
    EXPECT_STREQ(power::textOf(AnalogState::On), "on");
    EXPECT_STREQ(power::textOf(Refusal::None), "none");
    EXPECT_STREQ(power::textOf(Refusal::ChargeNotSafe), "charge_not_safe");
    EXPECT_STREQ(power::textOf(Refusal::Ota), "ota");
    EXPECT_STREQ(power::textOf(Refusal::PinError), "pin_error");
}
